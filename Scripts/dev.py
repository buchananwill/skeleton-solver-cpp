"""The one command (foundation decisions 40 to 44).

    python Scripts/dev.py format [path ...]        apply the formatter
    python Scripts/dev.py lint [path ...]          formatting, text rules and clang-tidy, read-only
    python Scripts/dev.py check                    before review: lint everything
    python Scripts/dev.py tooling                  the Python tooling tests

It takes no flag. The last line is `<operation>: ` and PASS (exit 0), FAIL (1: a check failed) or INCOMPLETE (2: what
could not run or was refused, named above it).
"""

from __future__ import annotations

import subprocess
import sys
from collections.abc import Callable, Sequence
from enum import IntEnum
from typing import NamedTuple

import lint
import toolchains
from lint_waivers import WAIVERS
from toolchains import REPOSITORY, Refusal, Toolchain


class Verdict(IntEnum):
    PASS = 0
    FAIL = 1
    INCOMPLETE = 2


def format_operation(toolchain: Toolchain, paths: Sequence[str]) -> Verdict:
    for name in lint.format_files(toolchain, REPOSITORY, paths):
        print(f"formatted {name}")
    return Verdict.PASS


def lint_operation(toolchain: Toolchain, paths: Sequence[str]) -> Verdict:
    for waiver in WAIVERS:
        print(f"waiver: {waiver.path}: {waiver.check}: {waiver.line} ({waiver.reason})")
    if not WAIVERS:
        print("waivers: none")
    findings = lint.lint(toolchain, REPOSITORY, paths, WAIVERS)
    for finding in findings:
        print(f"{finding.path}:{finding.line}: {finding.check}: {finding.message}")
    print(f"findings: {len(findings)}")
    return Verdict.FAIL if findings else Verdict.PASS


def check_operation(toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    commit = toolchains.git(REPOSITORY, "rev-parse", "HEAD").strip()
    changes = toolchains.git(REPOSITORY, "status", "--porcelain").splitlines()
    print(f"commit: {commit}")
    print("tree: not clean" if changes else "tree: clean")
    for change in changes:
        print(f"  {change}")
    return lint_operation(toolchain, [])


def tooling_operation(toolchain: Toolchain, _paths: Sequence[str]) -> Verdict:
    command = [sys.executable, "-B", "-m", "unittest", "discover", "-s", "Scripts", "-p", "test_*.py"]
    # The journal's tests run git by name.
    environment = toolchain.environment | {"PATH": f"{toolchain.environment['PATH']};{toolchains.GIT.parent}"}
    sys.stdout.flush()
    done = subprocess.run(command, cwd=REPOSITORY, env=environment, check=False)
    return Verdict.FAIL if done.returncode else Verdict.PASS


class Operation(NamedTuple):
    perform: Callable[[Toolchain, Sequence[str]], Verdict]
    takes_paths: bool


OPERATIONS = {
    "format": Operation(format_operation, True),
    "lint": Operation(lint_operation, True),
    "check": Operation(check_operation, False),
    "tooling": Operation(tooling_operation, False),
}


def attempt(name: str, targets: Sequence[str]) -> Verdict:
    operation = OPERATIONS.get(name)
    if operation is None:
        print(__doc__)
        print(f"refused: no operation named {name}")
        return Verdict.INCOMPLETE
    flags = [target for target in targets if target.startswith("-")]
    if flags or (targets and not operation.takes_paths):
        print(f"refused: {name} does not take {' '.join(flags or targets)}")
        return Verdict.INCOMPLETE
    try:
        toolchain = toolchains.resolve()
        print(f"toolchain: LLVM {toolchains.LLVM_VERSION} (pinned), MSVC {toolchain.msvc_version}, "
              f"SDK {toolchain.sdk_version}")
        return operation.perform(toolchain, targets)
    except Refusal as refusal:
        print(f"refused: {refusal}")
        return Verdict.INCOMPLETE


def main(arguments: Sequence[str]) -> int:
    name = arguments[0] if arguments else "dev"
    verdict = attempt(name, arguments[1:])
    print(f"{name}: {verdict.name}")
    return int(verdict)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
