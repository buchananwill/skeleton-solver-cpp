"""The one command (foundation decisions 40 to 44).

    python Scripts/dev.py <operation> [what to act on]

With no operation, it lists them. It takes no flag. The last line is `<operation>: ` and PASS (exit 0), FAIL (1: a
check failed) or INCOMPLETE (2: what could not run or was refused, named above it).
"""

from __future__ import annotations

import sys
import traceback
from collections.abc import Callable, Sequence
from pathlib import Path
from typing import NamedTuple

try:
    import builds
    import bundle
    import gate
    import host_toolchain
    import hosts
    import lint_files
    import gate_checks
    import lint
    import oracle_runtime
    import pictures
    import programs
    import provision
    import tree_state
    from lint_files import Finding
    from lint_targets import Scope, Targets
    from lint_waivers import WAIVERS
    from programs import Refusal
    from toolchains import REPOSITORY, Toolchain
    from verdicts import Verdict, verdict_of, worst
except Exception:  # a tool that cannot be loaded, hand-edited waivers among them, still ends with its verdict line
    if __name__ != "__main__":
        raise
    # Verdict may be what failed to load, so INCOMPLETE is spelt out, and the trace is made printable anywhere.
    print(traceback.format_exc().encode("ascii", "backslashreplace").decode())
    print(f"{sys.argv[1] if sys.argv[1:] else 'dev'}: INCOMPLETE")
    sys.exit(2)

ORACLE_MODES = ("export", "check")
ORACLE_SECONDS = 1800
VIEWER_RUN = "run"
VIEWER_CHECK = "check"
VIEWER_MODES = (VIEWER_RUN, VIEWER_CHECK)


def format_operation(toolchain: Toolchain, paths: Sequence[str]) -> Verdict:
    for name in lint.format_files(toolchain, REPOSITORY, paths):
        print(f"formatted {name}")
    return Verdict.PASS


def lint_and_report(toolchain: Toolchain, paths: Sequence[str], opening: Callable[[], None] = lambda: None,
                    unwaivable: Callable[[], Sequence[Finding]] = tuple,
                    scope: Scope = Scope.ARCHITECTURE_BRANCHES) -> Verdict:
    """Lint and report. `opening` runs once the run has its turn at clang, and `unwaivable` after lint, so that neither
    reads the tree as it stood before a wait."""

    def opened() -> None:
        opening()
        lint.report_waivers(WAIVERS)

    targets = Targets(toolchain, scope)
    linted = lint.lint_paths(toolchain, REPOSITORY, paths, WAIVERS, opened, targets=targets)
    print(targets.summary())
    return reported_with(linted, unwaivable)


def reported_with(linted: lint.Report, unwaivable: Callable[[], Sequence[Finding]]) -> Verdict:
    return lint.report_findings(lint.joined_with(linted, unwaivable()))


def source_findings() -> Sequence[Finding]:
    return gate_checks.source_findings(REPOSITORY)


def lint_operation(toolchain: Toolchain, paths: Sequence[str]) -> Verdict:
    return lint_and_report(toolchain, paths)


def check_with(toolchain: Toolchain, scope: Scope) -> Verdict:
    def opening() -> None:
        tree_state.report_tree(REPOSITORY)
        print(f"clang-tidy left to viewer check: {len(lint.window_files(REPOSITORY))} files")

    return lint_and_report(toolchain, [], opening, source_findings, scope=scope)


def check_operation(toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    return check_with(toolchain, Scope.ARCHITECTURE_BRANCHES)


def check_full_operation(toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    return check_with(toolchain, Scope.EVERY_FILE)


def tooling_operation(toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    command = [sys.executable, "-B", "-m", "unittest", "discover", "-s", "Scripts", "-p", "test_*.py"]
    # The journal's tests run git by name.
    failed = programs.stream(command, programs.with_git(toolchain.environment), REPOSITORY)
    return verdict_of(failed)


def agent_operation(_toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    import agent_context

    return agent_context.check(REPOSITORY)


def is_source_input(name: str) -> bool:
    """Whether the source checks read the file or a directory holding it."""
    return any(lint_files.at_or_beneath([name], each) for each in gate_checks.SOURCE_INPUTS)


def lint_changed_cpp(toolchain: Toolchain, names: Sequence[str]) -> Verdict:
    """Lint of the changed C++ files that exist, by absolute path so that no working directory matters, and the source
    checks, which a deleted or vendored file, or a change to what they read, changes as well."""
    existing = [str(REPOSITORY / name) for name in lint_files.cpp_files(names) if (REPOSITORY / name).is_file()]
    if existing:
        return lint_and_report(toolchain, existing, unwaivable=source_findings)
    return reported_with(lint.Report([], []), source_findings)


def validate_operation(toolchain: Toolchain, paths: Sequence[str]) -> Verdict:
    unstaged = lint_files.listed_names(REPOSITORY, "diff", "--no-renames", "--name-only")
    staged = lint_files.listed_names(REPOSITORY, "diff", "--cached", "--no-renames", "--name-only")
    untracked = lint_files.listed_names(REPOSITORY, "ls-files", "--others", "--exclude-standard")
    if both := sorted(unstaged & staged):
        raise Refusal(f"staged and working-tree content differ, so the commit would not be what was checked: "
                      f"{' '.join(both)}")
    names = sorted(unstaged | staged | untracked)
    results = [agent_operation(toolchain, paths)]
    if any(name in lint_files.LINT_INPUTS for name in names):
        results.append(check_operation(toolchain, paths))
    elif any(lint_files.is_cpp(name) or is_source_input(name) for name in names):
        results.append(lint_changed_cpp(toolchain, names))
    if any(name.startswith("Notes/") for name in names):
        command = [sys.executable, "-B", "Scripts/notes_schema.py", "check"]
        results.append(verdict_of(programs.stream(command, toolchain.environment, REPOSITORY)))
    if any(name.startswith("Scripts/") and name.endswith(".py") for name in names):
        results.append(tooling_operation(toolchain, paths))
    return worst(results)


def goal_operation(goal: builds.Goal) -> Callable[[Toolchain, Sequence[str]], Verdict]:
    """configure, build or test: the preset it is given, and for test a filter."""

    def perform(toolchain: Toolchain, targets: Sequence[str]) -> Verdict:
        preset, *filters = targets
        test_filter = filters[0] if filters else None
        return builds.run_goal(goal, [preset], toolchain, test_filter)

    return perform


def verify_operation(toolchain: Toolchain, targets: Sequence[str]) -> Verdict:
    if targets not in ([], ["all"]):
        raise Refusal(f"verify takes no argument or all, not {' '.join(targets)}")
    opening = tree_state.read_tree(REPOSITORY)
    checked = check_operation(toolchain, [])
    presets = hosts.ROSTER.presets if targets else hosts.ROSTER.closing
    tested = builds.run_goal(builds.test, presets, toolchain)
    return worst([checked, tested, builds.compare_pictures(presets), tree_state.judge_tree(REPOSITORY, opening)])


def provision_operation(_targets: Sequence[str]) -> Verdict:
    provision.run()
    oracle_runtime.run()
    return Verdict.PASS


def bundle_operation(_toolchain: Toolchain, _targets: Sequence[str]) -> Verdict:
    bundle.run(REPOSITORY)
    return Verdict.PASS


def gate_operation(toolchain: Toolchain, _targets: Sequence[str]) -> Verdict:
    return gate.run(toolchain)


def render_operation(toolchain: Toolchain, targets: Sequence[str]) -> Verdict:
    cases = pictures.select_cases(pictures.read_cases(REPOSITORY), targets[0] if targets else None)
    return builds.run_goal(builds.render_of(cases), [hosts.ROSTER.reference], toolchain)


def upstream_root(argument: str) -> str:
    """The upstream checkout the argument names, relative to the repository as the exporter reads it."""
    root = (REPOSITORY / argument).resolve()
    if not root.is_dir():
        raise Refusal(f"no upstream directory at {argument}")
    return str(root)


def oracle_operation(toolchain: Toolchain, targets: Sequence[str]) -> Verdict:
    mode, *roots = targets
    if mode not in ORACLE_MODES:
        raise Refusal(f"oracle does not take {mode}: {' or '.join(ORACLE_MODES)}")
    node, upstream = oracle_runtime.prepare([upstream_root(root) for root in roots])
    # The exporter reads upstream through git by name.
    command = [node, REPOSITORY / "tools" / "oracle" / "main.mjs", mode, *upstream]
    try:
        code = programs.stream(command, programs.with_git(programs.bare_environment()), REPOSITORY, ORACLE_SECONDS)
    except programs.Timeout as timeout:
        print(timeout)
        return Verdict.FAIL
    return verdict_of(code)


def case_file_of(named: Sequence[str]) -> Path | None:
    """The file of the case named, resolved before any build as `render` does, or None where none is named."""
    if not named:
        return None
    return REPOSITORY / pictures.select_cases(pictures.read_cases(REPOSITORY), named[0])[0].path


def viewer_operation(toolchain: Toolchain, targets: Sequence[str]) -> Verdict:
    mode, *named = targets
    if mode not in VIEWER_MODES:
        raise Refusal(f"viewer does not take {mode}: {' or '.join(VIEWER_MODES)}")
    if mode == VIEWER_RUN:
        return builds.run_viewer(toolchain, case_file_of(named))
    if named:
        raise Refusal(f"viewer check takes no argument, not {' '.join(named)}")
    return builds.check_viewer(toolchain)


class Operation(NamedTuple):
    perform: Callable[[Sequence[str]], Verdict]
    usage: str  # what it acts on, as its usage line shows it
    summary: str
    fewest: int = 0
    most: int | None = 0  # None for no bound


def with_toolchain(perform: Callable[[Toolchain, Sequence[str]], Verdict]) -> Callable[[Sequence[str]], Verdict]:
    """What resolves this host's toolchain, says which it is and gives it to the operation."""

    def resolved(targets: Sequence[str]) -> Verdict:
        toolchain = host_toolchain.resolve()
        print(f"toolchain: {toolchain.description}")
        return perform(toolchain, targets)

    return resolved


OPERATIONS = {
    "format": Operation(with_toolchain(format_operation), "[path ...]", "apply the formatter", most=None),
    "lint": Operation(with_toolchain(lint_operation), "[path ...]", "formatting, text rules and clang-tidy, read-only",
                      most=None),
    "check": Operation(with_toolchain(check_operation), "", "lint everything and run source checks before each build"),
    "check-full": Operation(with_toolchain(check_full_operation), "", "check with both targets reading every file, a "
                            "stage of the gate before a merge to main"),
    "configure": Operation(with_toolchain(goal_operation(builds.configure)), "<preset>", "configure a preset", fewest=1,
                           most=1),
    "build": Operation(with_toolchain(goal_operation(builds.build)), "<preset>", "build a preset, configuring first",
                       fewest=1, most=1),
    "test": Operation(with_toolchain(goal_operation(builds.test)), "<preset> [filter]", "build, test and judge a preset; "
                      "unfiltered, draw its pictures and check parity", fewest=1, most=2),
    "verify": Operation(with_toolchain(verify_operation), "[all]", f"check, test the closing presets, or all "
                        f"{len(hosts.ROSTER.presets)}, and compare their pictures", most=1),
    "gate": Operation(with_toolchain(gate_operation), "", "test a snapshot of the tree on every preset and prove every "
                      "detector"),
    "provision": Operation(provision_operation, "", "build or confirm the Linux workspace's toolchain and "
                         "the oracle's runtime"),
    "bundle": Operation(with_toolchain(bundle_operation), "", "write the branch's commits that origin lacks into "
                        "build/bundles"),
    "render": Operation(with_toolchain(render_operation), "[case id]", f"draw the roster, or one case, into "
                        f"{builds.RENDER_DIRECTORY}", most=1),
    "oracle": Operation(with_toolchain(oracle_operation), "export|check [upstream-root]", "prove the oracle export, then "
                        "replace or compare tests/oracle", fewest=1, most=2),
    "viewer": Operation(with_toolchain(viewer_operation), f"{VIEWER_RUN} [case id]|{VIEWER_CHECK}",
                        f"build {hosts.ROSTER.viewer}, then run the window, or clang-tidy its sources and run the frame "
                        "check", fewest=1, most=2),
    "agent-check": Operation(with_toolchain(agent_operation), "", "check agent guidance, read-only"),
    "validate-changes": Operation(with_toolchain(validate_operation), "", "select checks for staged, unstaged and "
                                  "untracked changes, read-only"),
    "tooling": Operation(with_toolchain(tooling_operation), "", "the Python tooling tests"),
}


def usage_lines() -> list[str]:
    calls = {name: f"python Scripts/dev.py {name} {each.usage}".rstrip() for name, each in OPERATIONS.items()}
    width = max(len(call) for call in calls.values())
    return [f"    {call:<{width}}  {OPERATIONS[name].summary}" for name, call in calls.items()]


def dispatch(name: str, targets: Sequence[str]) -> Verdict:
    operation = OPERATIONS.get(name)
    if operation is None:
        print("\n".join(usage_lines()))
        raise Refusal(f"no operation named {name}" if name else "no operation was given")
    flags = [target for target in targets if target.startswith("-")]
    if flags or (operation.most is not None and len(targets) > operation.most):
        raise Refusal(f"{name} does not take {' '.join(flags or targets)}")
    if len(targets) < operation.fewest:
        raise Refusal(f"{name} needs {operation.usage}")
    if name in hosts.ROSTER.refused_operations:
        raise Refusal(hosts.ROSTER.refused_operations[name])
    return operation.perform(targets)


def main(arguments: Sequence[str]) -> int:
    # A character the console's code page lacks must not cost the findings or the verdict line.
    for output in (sys.stdout, sys.stderr):
        output.reconfigure(errors="backslashreplace")
    name, *targets = arguments or [""]
    try:
        verdict = dispatch(name, targets)
    except Refusal as refusal:
        print(programs.refusal_line(refusal))
        verdict = Verdict.INCOMPLETE
    except Exception:  # every operation ends with its verdict line, whatever stopped it
        print("\n".join(programs.unforeseen_lines("operation")))
        verdict = Verdict.INCOMPLETE
    print(f"{name or 'dev'}: {verdict.name}")
    return verdict.value


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
