"""The format and lint operations over every C++ file the repository tracks or has not ignored.

Lint decisions 45 to 57 and 74.
"""

from __future__ import annotations

from collections.abc import Sequence, Set
from functools import partial
from pathlib import Path
from typing import NamedTuple

import lint_files
import lint_source
import lint_text_rules
import lint_tidy
import programs
from lint_files import Finding
from lint_waivers import Waiver
from programs import Refusal
from toolchains import Toolchain, Verdict, worst

FORMAT_CHECK = "format"
OWN_CHECKS = lint_text_rules.CHECKS | {lint_tidy.UNREACHED_BRANCH_CHECK, FORMAT_CHECK}  # lint's, not clang-tidy's
WAIVER_CHECK = "waiver"
UNWAIVABLE = frozenset({FORMAT_CHECK, lint_text_rules.SUPPRESSION_CHECK, lint_files.REFUSED_CONFIGURATION,
                        lint_files.REFUSED_EXTENSION, lint_text_rules.RAW_POINTER_MEMBER_CHECK, WAIVER_CHECK})


class Report(NamedTuple):
    findings: list[Finding]
    refusals: list[str]  # what could not run, so that its findings are not known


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


def file_findings(toolchain: Toolchain, root: Path, relative: str) -> Report:
    """Everything lint says of one .h or .cpp file, waivers aside; a pass that cannot run leaves the others standing."""
    passes = [partial(format_findings, toolchain, root, relative)]
    text = lint_files.read_source(root / relative)
    if relative in lint_files.NOT_LINTED:
        passes.append(partial(lint_text_rules.suppression_findings, relative, text))
    else:
        passes += [partial(lint_text_rules.text_findings, relative, text),
                   partial(lint_tidy.unreached_findings, toolchain, root, relative, lint_source.scan(text)),
                   partial(lint_tidy.tidy_findings, toolchain, root, relative)]
    report = Report([], [])
    for each in passes:
        try:
            report.findings.extend(each())
        except Refusal as refusal:
            report.refusals.append(str(refusal))
    return report


def lint_paths(toolchain: Toolchain, root: Path, paths: Sequence[str], waivers: Sequence[Waiver]) -> Report:
    """The tree's refusals, which every run reports, and what lint says of the selected files, waivers applied."""
    listed = lint_files.listed_files(root)
    selected = lint_files.select(root, lint_files.cpp_files(listed), paths)
    judged = [name for name in selected if lint_files.has_house_suffix(name)]
    reports = programs.parallel_map(partial(file_findings, toolchain, root), judged)
    found = lint_files.tree_findings(listed) + [finding for report in reports for finding in report.findings]
    in_scope = [waiver for waiver in waivers if not paths or waiver.path in selected]
    unchecked = {name for name, report in zip(judged, reports) if report.refusals}
    return Report(sorted(set(apply_waivers(root, found, in_scope, unchecked))),
                  [refusal for report in reports for refusal in report.refusals])


def joined_with(report: Report, found: Sequence[Finding]) -> Report:
    """The report with findings added after its waivers applied, so that no waiver can reach them."""
    return Report(sorted({*report.findings, *found}), report.refusals)


def report_waivers(waivers: Sequence[Waiver]) -> None:
    for waiver in waivers:
        print(f"waiver: {waiver.path}: {waiver.check}: {waiver.line} ({waiver.reason})")
    if not waivers:
        print("waivers: none")


def report_findings(report: Report) -> Verdict:
    for finding in report.findings:
        print(f"{finding.path}:{finding.line}: {finding.check}: {finding.message}")
    for refusal in report.refusals:
        print(programs.refusal_line(refusal))
    print(f"findings: {len(report.findings)}")
    return worst([Verdict.FAIL if report.findings else Verdict.PASS,
                  Verdict.INCOMPLETE if report.refusals else Verdict.PASS])
