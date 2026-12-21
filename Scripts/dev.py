"""The one command (foundation decisions 40 to 44).

    python Scripts/dev.py <operation> [what to act on]

With no operation, it lists them. It takes no flag. The last line is `<operation>: ` and PASS (exit 0), FAIL (1: a
check failed) or INCOMPLETE (2: what could not run or was refused, named above it).
"""

from __future__ import annotations

import sys
import traceback
from collections.abc import Callable, Sequence
from functools import partial
from typing import NamedTuple

try:
    import builds
    import lint_files
    import gate_checks
    import lint
    import pictures
    import programs
    import toolchains
    from lint_files import Finding
    from lint_waivers import WAIVERS
    from programs import Refusal
    from toolchains import REPOSITORY, Toolchain, Verdict, verdict_of, worst
except Exception:  # a tool that cannot be loaded, hand-edited waivers among them, still ends with its verdict line
    if __name__ != "__main__":
        raise
    # Verdict may be what failed to load, so INCOMPLETE is spelt out, and the trace is made printable anywhere.
    print(traceback.format_exc().encode("ascii", "backslashreplace").decode())
    print(f"{sys.argv[1] if sys.argv[1:] else 'dev'}: INCOMPLETE")
    sys.exit(2)

ORACLE_MODES = ("export", "check")
ORACLE_SECONDS = 1800
VIEWER_MODES = ("check",)


def format_operation(toolchain: Toolchain, paths: Sequence[str]) -> Verdict:
    for name in lint.format_files(toolchain, REPOSITORY, paths):
        print(f"formatted {name}")
    return Verdict.PASS


def lint_and_report(toolchain: Toolchain, paths: Sequence[str], opening: Callable[[], None] = lambda: None,
                    unwaivable: Callable[[], Sequence[Finding]] = tuple) -> Verdict:
    """Lint and report. `opening` runs once the run has its turn at clang, and `unwaivable` after lint, so that neither
    reads the tree as it stood before a wait."""

    def opened() -> None:
        opening()
        lint.report_waivers(WAIVERS)

    linted = lint.lint_paths(toolchain, REPOSITORY, paths, WAIVERS, opened)
    return lint.report_findings(lint.joined_with(linted, unwaivable()))


def lint_operation(toolchain: Toolchain, paths: Sequence[str]) -> Verdict:
    return lint_and_report(toolchain, paths)


def check_operation(toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    def opening() -> None:
        programs.report_tree(REPOSITORY)
        print(f"clang-tidy left to viewer check: {len(lint.window_files(REPOSITORY))} files")

    return lint_and_report(toolchain, [], opening, partial(gate_checks.source_findings, REPOSITORY))


def tooling_operation(toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    command = [sys.executable, "-B", "-m", "unittest", "discover", "-s", "Scripts", "-p", "test_*.py"]
    # The journal's tests run git by name.
    failed = programs.stream(command, programs.with_git(toolchain.environment), REPOSITORY)
    return verdict_of(failed)


def agent_operation(_toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    import agent_context
    from pathlib import Path

    return verdict_of(agent_context.check(REPOSITORY, Path.home()))


def validate_operation(toolchain: Toolchain, paths: Sequence[str]) -> Verdict:
    scope = ("--", ".", ":(exclude,top)ue-src")
    changes = [programs.git(REPOSITORY, "diff", *options, "--no-renames", "--name-only", "-z", *scope)
               for options in ((), ("--cached",))]
    changes.append(programs.git(REPOSITORY, "ls-files", "--others", "--exclude-standard", "-z", *scope))
    names = sorted({name for listing in changes for name in listing.split("\0") if name})
    results = [agent_operation(toolchain, paths)]
    cpp = [name for name in lint_files.cpp_files(names) if (REPOSITORY / name).is_file()]
    if cpp:
        results.append(lint_operation(toolchain, cpp))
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
    checked = check_operation(toolchain, [])
    presets = builds.PRESETS if targets else builds.CLOSING_PRESETS
    tested = builds.run_goal(builds.test, presets, toolchain)
    return worst([checked, tested, builds.compare_pictures(presets)])


def render_operation(toolchain: Toolchain, targets: Sequence[str]) -> Verdict:
    cases = pictures.select_cases(pictures.read_cases(REPOSITORY), targets[0] if targets else None)
    return builds.run_goal(builds.render_of(cases), [builds.REFERENCE_PRESET], toolchain)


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
    node = programs.require_tool(programs.NODE, [programs.NODE_ROOT])
    # The exporter reads upstream through git by name.
    command = [node, REPOSITORY / "tools" / "oracle" / "main.mjs", mode, *map(upstream_root, roots)]
    try:
        code = programs.stream(command, programs.with_git(programs.bare_environment()), REPOSITORY, ORACLE_SECONDS)
    except programs.Timeout as timeout:
        print(timeout)
        return Verdict.FAIL
    return verdict_of(code)


def viewer_operation(toolchain: Toolchain, targets: Sequence[str]) -> Verdict:
    (mode,) = targets
    if mode not in VIEWER_MODES:
        raise Refusal(f"viewer does not take {mode}: {' or '.join(VIEWER_MODES)}")
    return builds.check_viewer(toolchain)


class Operation(NamedTuple):
    perform: Callable[[Toolchain, Sequence[str]], Verdict]
    usage: str  # what it acts on, as its usage line shows it
    summary: str
    fewest: int = 0
    most: int | None = 0  # None for no bound


OPERATIONS = {
    "format": Operation(format_operation, "[path ...]", "apply the formatter", most=None),
    "lint": Operation(lint_operation, "[path ...]", "formatting, text rules and clang-tidy, read-only", most=None),
    "check": Operation(check_operation, "", "lint everything and run source checks before each build"),
    "configure": Operation(goal_operation(builds.configure), "<preset>", "configure a preset", fewest=1, most=1),
    "build": Operation(goal_operation(builds.build), "<preset>", "build a preset, configuring first", fewest=1, most=1),
    "test": Operation(goal_operation(builds.test), "<preset> [filter]", "build, test and judge a preset; unfiltered, draw its "
                      "pictures", fewest=1, most=2),
    "verify": Operation(verify_operation, "[all]", "check, test the closing presets, or all fifteen, and compare their "
                        "pictures", most=1),
    "render": Operation(render_operation, "[case id]", f"draw the roster, or one case, into {builds.RENDER_DIRECTORY}",
                        most=1),
    "oracle": Operation(oracle_operation, "export|check [upstream-root]", "prove the oracle export, then replace or "
                        "compare tests/oracle", fewest=1, most=2),
    "viewer": Operation(viewer_operation, "|".join(VIEWER_MODES), f"build {builds.VIEWER_PRESET}, then clang-tidy the "
                        "window's sources and run the frame check", fewest=1, most=1),
    "agent-check": Operation(agent_operation, "", "check agent guidance and locate user skills"),
    "validate-changes": Operation(validate_operation, "", "select checks for local changes"),
    "tooling": Operation(tooling_operation, "", "the Python tooling tests"),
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
    toolchain = toolchains.resolve()
    print(f"toolchain: LLVM {toolchains.LLVM_VERSION} (pinned), MSVC {toolchain.msvc_version}, "
          f"SDK {toolchain.sdk_version}")
    return operation.perform(toolchain, targets)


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
