"""The one command (foundation decisions 40 to 44).

    python Scripts/dev.py <operation> [what to act on]

With no operation, it lists them. It takes no flag. The last line is `<operation>: ` and PASS (exit 0), FAIL (1: a
check failed) or INCOMPLETE (2: what could not run or was refused, named above it).
"""

from __future__ import annotations

import sys
import traceback
from collections.abc import Callable, Sequence
from typing import NamedTuple

try:
    import builds
    import lint
    import programs
    import toolchains
    from lint_waivers import WAIVERS
    from programs import Refusal
    from toolchains import REPOSITORY, Toolchain, Verdict
except Exception:  # a tool that cannot be loaded, hand-edited waivers among them, still ends with its verdict line
    if __name__ != "__main__":
        raise
    # Verdict may be what failed to load, so INCOMPLETE is spelt out, and the trace is made printable anywhere.
    print(traceback.format_exc().encode("ascii", "backslashreplace").decode())
    print(f"{sys.argv[1] if sys.argv[1:] else 'dev'}: INCOMPLETE")
    sys.exit(2)


def format_operation(toolchain: Toolchain, paths: Sequence[str]) -> Verdict:
    for name in lint.format_files(toolchain, REPOSITORY, paths):
        print(f"formatted {name}")
    return Verdict.PASS


def lint_operation(toolchain: Toolchain, paths: Sequence[str]) -> Verdict:
    lint.report_waivers(WAIVERS)
    return lint.report_findings(lint.lint_paths(toolchain, REPOSITORY, paths, WAIVERS))


def check_operation(toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    programs.report_tree(REPOSITORY)
    return lint_operation(toolchain, [])


def tooling_operation(toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    command = [sys.executable, "-B", "-m", "unittest", "discover", "-s", "Scripts", "-p", "test_*.py"]
    # The journal's tests run git by name.
    failed = programs.stream(command, programs.with_git(toolchain.environment), REPOSITORY)
    return Verdict.FAIL if failed else Verdict.PASS


ORACLE_MODES = ("export", "check")


def goal_operation(goal: str) -> Callable[[Toolchain, Sequence[str]], Verdict]:
    """configure, build or test: the preset it is given, and for test a filter."""

    def perform(toolchain: Toolchain, targets: Sequence[str]) -> Verdict:
        preset, *filters = targets
        return builds.run_goal(goal, [preset], toolchain, *filters)

    return perform


def verify_operation(toolchain: Toolchain, targets: Sequence[str]) -> Verdict:
    if targets not in ([], ["all"]):
        raise Refusal(f"verify takes no argument or all, not {' '.join(targets)}")
    checked = check_operation(toolchain, [])
    presets = builds.PRESETS if targets else builds.CLOSING_PRESETS
    return builds.worst([checked, builds.run_goal("test", presets, toolchain)])


def oracle_operation(toolchain: Toolchain, targets: Sequence[str]) -> Verdict:
    mode, *root = targets
    if mode not in ORACLE_MODES:
        raise Refusal(f"oracle does not take {mode}: {' or '.join(ORACLE_MODES)}")
    node = programs.require_tool(programs.NODE, [programs.NODE_ROOT])
    # The exporter reads upstream through git by name.
    command = [node, REPOSITORY / "tools" / "oracle" / "main.mjs", mode, *root]
    code = programs.stream(command, programs.with_git(programs.bare_environment()), REPOSITORY)
    return {0: Verdict.PASS, 2: Verdict.INCOMPLETE}.get(code, Verdict.FAIL)


class Operation(NamedTuple):
    perform: Callable[[Toolchain, Sequence[str]], Verdict]
    usage: str  # what it acts on, as its usage line shows it
    summary: str
    fewest: int = 0
    most: int | None = 0  # None for no bound


OPERATIONS = {
    "format": Operation(format_operation, "[path ...]", "apply the formatter", most=None),
    "lint": Operation(lint_operation, "[path ...]", "formatting, text rules and clang-tidy, read-only", most=None),
    "check": Operation(check_operation, "", "before review: lint everything"),
    "configure": Operation(goal_operation("configure"), "<preset>", "configure a preset", fewest=1, most=1),
    "build": Operation(goal_operation("build"), "<preset>", "build a preset, configuring first", fewest=1, most=1),
    "test": Operation(goal_operation("test"), "<preset> [filter]", "build, then test and judge a preset", fewest=1,
                      most=2),
    "verify": Operation(verify_operation, "[all]", "check, then test the closing presets, or all fifteen", most=1),
    "oracle": Operation(oracle_operation, "export|check [upstream-root]", "prove the oracle export, then replace or "
                        "compare tests/oracle", fewest=1, most=2),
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
        print(f"refused: {refusal}")
        verdict = Verdict.INCOMPLETE
    except Exception:  # every operation ends with its verdict line, whatever stopped it
        traceback.print_exc(file=sys.stdout)
        print("refused: the operation could not run to its end")
        verdict = Verdict.INCOMPLETE
    print(f"{name or 'dev'}: {verdict.name}")
    return verdict.value


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
