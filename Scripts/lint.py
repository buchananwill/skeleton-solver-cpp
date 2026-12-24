"""The format and lint operations over every C++ file the repository tracks or has not ignored.

Lint decisions 45 to 57, 74, 86 to 92 and 98 to 100.
"""

from __future__ import annotations

import contextlib
from collections.abc import Callable, Sequence, Set
from functools import partial
from pathlib import Path
from typing import NamedTuple

import lint_files
import lint_lock
import lint_source
import lint_targets
import lint_text_rules
import lint_tidy
import lint_type_names
import programs
from lint_files import Finding
from lint_waivers import Waiver
from programs import Refusal
from toolchains import Toolchain
from verdicts import Verdict, worst

FORMAT_CHECK = "format"
# Each check that reads every file, whatever files a run selected.
WHOLE_TREE_SCANS = {lint_type_names.CHECK: lint_type_names.duplicate_type_findings}
OWN_CHECKS = lint_text_rules.CHECKS | {  # lint's, not clang-tidy's
    lint_tidy.UNREACHED_BRANCH_CHECK, FORMAT_CHECK, *WHOLE_TREE_SCANS}
WAIVER_CHECK = "waiver"
UNWAIVABLE = frozenset({FORMAT_CHECK, lint_text_rules.SUPPRESSION_CHECK, lint_files.REFUSED_CONFIGURATION,
                        lint_files.REFUSED_EXTENSION, lint_text_rules.RAW_POINTER_MEMBER_CHECK, WAIVER_CHECK})


class Report(NamedTuple):
    findings: list[Finding]
    refusals: list[str]  # what could not run, so that its findings are not known


Pass = Callable[[], list[Finding]]


# -- formatting --------------------------------------------------------------------------------------------------------


def assumed_name(root: Path, relative: str) -> Path:
    """The formatter's name for standard input: it names no existing file, as `relative` is one, and keeps the base name
    and extension. clang-format applies an ancestor's ignore file to the name of an existing file and writes nothing."""
    return root / relative / Path(relative).name


def read_and_format(toolchain: Toolchain, root: Path, relative: str) -> tuple[bytes, bytes]:
    """The file's bytes, and those the formatter would write, given on standard input so that no ignore file applies."""
    original = (root / relative).read_bytes()
    command = [toolchain.clang_format, f"--style=file:{root / lint_files.FORMAT_CONFIG}",
               f"--assume-filename={assumed_name(root, relative)}"]
    done = programs.run_or_refuse(f"clang-format on {relative}", command, toolchain.environment, data=original)
    if done.stderr:
        raise Refusal(f"clang-format complained of {relative}: {programs.text_of(done.stderr).strip()}")
    if original and not done.stdout:
        raise Refusal(f"clang-format gave no output for {relative}, so it would empty the file")
    return original, done.stdout


def format_findings(toolchain: Toolchain, root: Path, relative: str) -> list[Finding]:
    original, wanted = read_and_format(toolchain, root, relative)
    if original == wanted:
        return []
    if b"\r" in original:
        return [Finding(relative, 1, FORMAT_CHECK, "CRLF line endings; run dev.py format")]
    pairs = zip(original.split(b"\n"), wanted.split(b"\n"))
    line = next((number for number, (old, new) in enumerate(pairs, 1) if old != new), original.count(b"\n") + 1)
    return [Finding(relative, line, FORMAT_CHECK, "not formatted; run dev.py format")]


def format_files(toolchain: Toolchain, root: Path, paths: Sequence[str]) -> list[str]:
    """Format the selected files in place and return those that changed."""
    selected = lint_files.select(root, lint_files.cpp_files(lint_files.listed_files(root)), paths)
    refused = [name for name in selected if not lint_files.has_house_suffix(name)]
    if refused:
        raise Refusal(f"{lint_files.HOUSE_SUFFIXES_ONLY}: {', '.join(refused)}")
    changed = []
    for name in selected:
        original, wanted = read_and_format(toolchain, root, name)
        if wanted != original:
            (root / name).write_bytes(wanted)
            changed.append(name)
    return changed


# -- waivers -----------------------------------------------------------------------------------------------------------


def can_be_waived(check: str) -> bool:
    return check not in UNWAIVABLE and not check.startswith("clang-diagnostic-")


def source_line(root: Path, finding: Finding) -> str:
    lines = lint_files.read_source(root / finding.path).split("\n")
    return lines[finding.line - 1].strip() if 0 < finding.line <= len(lines) else ""


def apply_waivers(root: Path, findings: Sequence[Finding], waivers: Sequence[Waiver],
                  unchecked: Set[str] = frozenset()) -> list[Finding]:
    """Drop what each waiver names, and report a waiver that cannot stand.

    Of an `unchecked` file not every finding is known, so a waiver that matches none there is not called stale.
    """
    remaining = list(findings)
    for waiver in waivers:
        if not can_be_waived(waiver.check):
            remaining.append(Finding(waiver.path, 0, WAIVER_CHECK, f"{waiver.check} cannot be waived"))
            continue
        named = [each for each in remaining
                 if each.path == waiver.path and each.check == waiver.check and source_line(root, each) == waiver.line]
        lines = {each.line for each in named}
        if len(lines) == 1:
            remaining = [each for each in remaining if each not in named]
        elif lines or waiver.path not in unchecked:
            problem = "stale" if not lines else "ambiguous"
            remaining.append(Finding(waiver.path, 0, WAIVER_CHECK,
                                     f"{problem}: {waiver.check} matches {len(lines)} lines reading: {waiver.line}"))
    return remaining


# -- lint --------------------------------------------------------------------------------------------------------------


def compiled_passes(toolchain: Toolchain, root: Path, relative: str, text: str,
                    targets: lint_targets.Targets) -> list[Pass]:
    """The clang passes, which read the file as compiled for the lint targets that read it. A window file's read
    fetched headers, so `viewer check` runs them."""
    source = lint_source.scan(text)
    job = lint_tidy.Job(toolchain, root, relative, targets.of(source))
    return [partial(lint_tidy.unreached_findings, job, source), partial(lint_tidy.tidy_findings, job)]


def has_clang_passes(relative: str) -> bool:
    """Whether `lint` and `check` run clang on the file."""
    return relative not in lint_files.NOT_LINTED and not lint_files.in_window(relative)


def file_passes(toolchain: Toolchain, root: Path, relative: str,
                targets: lint_targets.Targets) -> tuple[list[Pass], list[Pass]]:
    """One .h or .cpp file's passes in report order: those that run unheld, then the clang ones that take the lock."""
    unheld = [partial(format_findings, toolchain, root, relative)]
    text = lint_files.read_source(root / relative)
    if relative in lint_files.NOT_LINTED:
        return [*unheld, partial(lint_text_rules.suppression_findings, relative, text)], []
    unheld.append(partial(lint_text_rules.text_findings, relative, text))
    return unheld, compiled_passes(toolchain, root, relative, text, targets) if has_clang_passes(relative) else []


def run_passes(passes: Sequence[Pass]) -> Report:
    """What the passes say, in order; a pass that cannot run leaves the others standing."""
    report = Report([], [])
    for each in passes:
        try:
            report.findings.extend(each())
        except Refusal as refusal:
            report.refusals.append(str(refusal))
    return report


def file_findings(toolchain: Toolchain, root: Path, relative: str) -> Report:
    """Everything lint says of one .h or .cpp file on both targets, waivers aside, with no lock taken."""
    targets = lint_targets.Targets(toolchain, lint_targets.Scope.EVERY_FILE)
    unheld, clang = file_passes(toolchain, root, relative, targets)
    return run_passes([*unheld, *clang])


def report_of(root: Path, names: Sequence[str], reports: Sequence[Report], waivers: Sequence[Waiver],
              tree: Sequence[Finding] = ()) -> Report:
    """Each named file's findings joined to the tree's, and the waivers applied."""
    found = [*tree, *(finding for report in reports for finding in report.findings)]
    unchecked = {name for name, report in zip(names, reports) if report.refusals}
    return Report(sorted(set(apply_waivers(root, found, waivers, unchecked))),
                  [refusal for report in reports for refusal in report.refusals])


def is_left_to_viewer_check(waiver: Waiver) -> bool:
    """A waiver of what only the compiled analysis of a window file says, which `lint` does not run."""
    compiled = waiver.check not in OWN_CHECKS or waiver.check == lint_tidy.UNREACHED_BRANCH_CHECK
    return lint_files.in_window(waiver.path) and compiled


def judged_files(root: Path, paths: Sequence[str]) -> tuple[list[str], list[str], list[str]]:
    """The tree's listed files, the selected C++ files and those of them that lint judges."""
    listed = lint_files.listed_files(root)
    selected = lint_files.select(root, lint_files.cpp_files(listed), paths)
    return listed, selected, lint_files.house_files(selected)


def lock_where(root: Path, needed: bool) -> contextlib.AbstractContextManager[None]:
    """The account's lock for a run that has a file for clang; a run with none takes no lock."""
    return lint_lock.held(root) if needed else contextlib.nullcontext()


def clang_turn(root: Path, paths: Sequence[str]) -> contextlib.AbstractContextManager[None]:
    return lock_where(root, any(map(has_clang_passes, judged_files(root, paths)[2])))


def joined(first: Report, second: Report) -> Report:
    return Report(first.findings + second.findings, first.refusals + second.refusals)


def head_of(root: Path) -> str:
    """The commit HEAD names, or nothing before the first one."""
    return programs.git(root, "rev-parse", "--revs-only", "HEAD").strip()


def refuse_moved_head(root: Path, head: str) -> None:
    """A run's rules and waivers are those it started with, so a HEAD that moved during its wait is refused."""
    if head_of(root) != head:
        raise Refusal("HEAD moved while the run waited for clang; run it again")


def whole_tree_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    """What only the whole tree shows, which every run reports whatever files it selected."""
    names = lint_files.house_files(lint_files.cpp_files(listed))
    scanned = [finding for scan in WHOLE_TREE_SCANS.values() for finding in scan(root, names)]
    return [*lint_files.tree_findings(listed), *scanned]


def lint_paths(toolchain: Toolchain, root: Path, paths: Sequence[str], waivers: Sequence[Waiver],
               opening: Callable[[], None] = lambda: None, *, targets: lint_targets.Targets) -> Report:
    """The tree's findings, which every run reports, and what lint says of the selected files, waivers applied.

    The run has its turn at clang before it reads anything it reports, so that a wait leaves nothing stale. `opening`
    runs then, ahead of the reading, and prints what leads the report. `targets` chooses each file's lint targets and
    counts what it chose; a `clang -dM` that it could not run is a refusal of the run.
    """
    head = head_of(root)
    try:
        turn = clang_turn(root, paths)
    except Refusal:  # a run that cannot select its files still opens before it refuses
        opening()
        raise
    with turn:
        refuse_moved_head(root, head)
        opening()
        listed, selected, judged = judged_files(root, paths)
        stages = [file_passes(toolchain, root, name, targets) for name in judged]
        clang = programs.parallel_map(run_passes, [passes for _, passes in stages])
    unheld = programs.parallel_map(run_passes, [passes for passes, _ in stages])
    linted = [waiver for waiver in waivers if not is_left_to_viewer_check(waiver)]
    in_scope = [waiver for waiver in linted
                if not paths or waiver.path in selected or waiver.check in WHOLE_TREE_SCANS]
    report = report_of(root, judged, list(map(joined, unheld, clang)), in_scope, whole_tree_findings(root, listed))
    return joined(report, Report([], targets.refusals))


def window_files(root: Path) -> list[str]:
    """The files whose clang-tidy is `viewer check`'s."""
    listed = lint_files.cpp_files(lint_files.listed_files(root))
    return [name for name in lint_files.house_files(listed) if lint_files.in_window(name)]


def naming_unit(name: str, report: Report) -> Report:
    """The file's report with each finding that lies in another file naming the one that was analysed."""
    found = [finding if finding.path == name else finding._replace(message=f"{finding.message} (analysing {name})")
             for finding in report.findings]
    return Report(found, report.refusals)


def window_report(toolchain: Toolchain, root: Path, waivers: Sequence[Waiver]) -> Report:
    """What the compiled analysis says of every window file, against the fetched headers, waivers applied. It takes its
    turn at clang as `lint_paths` does."""
    head = head_of(root)
    with lock_where(root, bool(window_files(root))):
        refuse_moved_head(root, head)
        names = window_files(root)
        targets = lint_targets.Targets(toolchain, lint_targets.Scope.EVERY_FILE)
        stages = [compiled_passes(toolchain, root, name, lint_files.read_source(root / name), targets)
                  for name in names]
        reports = list(map(naming_unit, names, programs.parallel_map(run_passes, stages)))
    return report_of(root, names, reports, [waiver for waiver in waivers if is_left_to_viewer_check(waiver)])


def joined_with(report: Report, found: Sequence[Finding]) -> Report:
    """The report with findings added after its waivers applied, so that no waiver can reach them."""
    return Report(sorted({*report.findings, *found}), report.refusals)


def report_waivers(waivers: Sequence[Waiver]) -> None:
    for waiver in waivers:
        print(f"waiver: {waiver.path}: {waiver.check}: {waiver.line} ({waiver.reason})")
    if not waivers:
        print("waivers: none")


def report_lines(report: Report) -> list[str]:
    """A report as it is printed: each finding, then each refusal."""
    found = [f"{finding.path}:{finding.line}: {finding.check}: {finding.message}" for finding in report.findings]
    return [*found, *map(programs.refusal_line, report.refusals)]


def report_findings(report: Report) -> Verdict:
    for line in report_lines(report):
        print(line)
    print(f"findings: {len(report.findings)}")
    return worst([Verdict.FAIL if report.findings else Verdict.PASS,
                  Verdict.INCOMPLETE if report.refusals else Verdict.PASS])
