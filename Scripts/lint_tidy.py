"""The analysis that reads each file compiled: clang-tidy, and which branches the targets that read it compile.

Lint decisions 49, 50 and 98, and the LLVM 22 toolchain decisions 38 to 42.
"""

from __future__ import annotations

import json
import re
import subprocess
import tempfile
from collections.abc import Iterator, Sequence
from pathlib import Path
from typing import NamedTuple

import hosts
import programs
from lint_files import (DEVELOPMENT_FLAGS, GUARD, GUARD_END, PUBLIC_INCLUDE, TIDY_CONFIG, VENDORED, Finding, in_solver,
                        in_tests, in_window, is_header, relative_to_root)
from lint_source import Source
from programs import Refusal
from toolchains import Toolchain

UNREACHED_BRANCH_CHECK = "skeleton-unreached-branch"
CUSTOM_CHECKS_FLAG = "--experimental-custom-checks"  # on every run: without it clang-tidy 22 ignores custom checks
CONFIGURATION_ERROR = "clang-tidy-config"  # an error under this name refuses the file's analysis
ERRORS_EXIT_CODE = 1  # clang-tidy's where it has printed an error, and every warning is one
# skeleton_solver_imgui's public definitions.
WINDOW_DEFINITIONS = ("IMGUI_DISABLE_OBSOLETE_FUNCTIONS", "IMGUI_DISABLE_DEFAULT_FONT_BITMAP")
BRANCH_MARKER = "#pragma lint_branch"
CONDITIONAL = re.compile(r"\s*#\s*(if\w*|elif\w*|else|endif)\b")
CODELESS_DIRECTIVE = re.compile(r"\s*#(?!\s*define\b)")
PUBLIC_INCLUDE_DIRECTORY = re.compile(r"target_include_directories\(\s*\w+\s+PUBLIC\s+([^\s)]+)\s*\)")
CHECK_NAME = r"[\w.+=-]+"
# It names no file, so no diagnostic holds it, and the check list that brackets it may name it anywhere.
CONFIGURATION_ERROR_LINE = re.compile(rf"\[(?:{CHECK_NAME},)*{CONFIGURATION_ERROR}(?:,{CHECK_NAME})*\]")
DIAGNOSTIC = re.compile(rf"^(?P<path>.+?):(?P<line>\d+):\d+: (?:warning|error|fatal error): (?P<message>.*) "
                        rf"\[(?P<checks>{CHECK_NAME}(?:,{CHECK_NAME})*)\]$", re.MULTILINE)


def window_source_roots(root: Path) -> tuple[Path, Path]:
    """SDL's and Dear ImGui's sources for the tree at `root`: in it where a build fetched them, and otherwise provisioned."""
    sources = hosts.LINT.window_sources
    base = root if sources.provisioned_at is None else sources.provisioned_at
    return base / sources.sdl, base / sources.imgui


def flag_list(value: object) -> list[str]:
    if not isinstance(value, list) or not all(isinstance(each, str) for each in value):
        raise TypeError(f"{value!r} is no list of strings")
    return value


def read_flags(root: Path) -> list[str]:
    """The development build's flags that lint takes too: clang's warnings, with exceptions and RTTI off."""
    try:
        development = json.loads((root / DEVELOPMENT_FLAGS).read_text(encoding="utf-8"))
        warnings = development["warnings"]
        mode = development["exceptions_and_rtti"]["off"]
        return [*flag_list(warnings["gnu_and_clang"]), *flag_list(warnings["clang"]),
                *flag_list(mode["gnu_and_clang"]),
                *(f"-D{definition}" for definition in flag_list(mode["windows_definitions"]))]
    except (OSError, ValueError, KeyError, TypeError) as error:
        raise Refusal(f"could not read {DEVELOPMENT_FLAGS}: {error!r}") from error


def cmake_public_includes(root: Path) -> Iterator[Path]:
    """The include directories the demo's, the viewer's and the tools' targets publish, from their own CMake lists."""
    demo = root / "demo"
    for lists in (demo / "CMakeLists.txt", demo / "viewer" / "CMakeLists.txt",
                  *sorted((root / "tools").glob("*/CMakeLists.txt"))):
        if lists.is_file():
            for directory in PUBLIC_INCLUDE_DIRECTORY.findall(lists.read_text(encoding="utf-8")):
                yield lists.parent / directory


def compile_flags(root: Path, relative: str, target: str, development: Sequence[str]) -> list[str]:
    flags = ["--no-default-config", f"--target={target}", *hosts.LINT.target_flags[target], "-std=c++20", *development,
             "-I", str(root / PUBLIC_INCLUDE)]
    if not in_solver(relative):
        flags += ["-I", str(root), "-I", str(root / "solver" / "src"), "-I", str(root / "tests"), "-isystem",
                  str(root / VENDORED / "include")]
        for directory in cmake_public_includes(root):
            flags += ["-I", str(directory)]
    if in_window(relative):
        sdl, imgui = window_source_roots(root)
        flags += [flag for directory in (sdl / "include", imgui, imgui / "backends")
                  for flag in ("-isystem", str(directory))]
        flags += [f"-D{definition}" for definition in WINDOW_DEFINITIONS]
    if in_tests(relative) or in_window(relative):  # what the test target and the viewer's window library define
        oracle = (root / "tests" / "oracle").as_posix()
        flags.append(f'-DSKELETON_SOLVER_ORACLE_DIRECTORY="{oracle}"')
    if in_tests(relative):  # what the suites' program, the parity check and the solve's cases define
        manifest = (root / "tests" / "test_manifest.txt").as_posix()
        register = (root / "Notes" / "core" / "difference-register.md").as_posix()
        refusals = (root / "tests" / "package_bits" / "refusals").as_posix()
        flags += [f'-DSKELETON_SOLVER_TEST_MANIFEST="{manifest}"',
                  f'-DSKELETON_SOLVER_DIFFERENCE_REGISTER="{register}"',
                  f'-DSKELETON_SOLVER_PACKAGE_REFUSALS="{refusals}"']
    if is_header(relative):
        flags += ["-x", "c++-header"]
    if relative == GUARD_END:
        flags += ["-include", str(root / GUARD)]
    return flags


class Job(NamedTuple):
    """One file's compiled analysis: where it runs, the file, and the lint targets that read it (decision 98)."""

    toolchain: Toolchain
    root: Path
    relative: str
    targets: Sequence[str]


class Branch(NamedTuple):
    line: int  # the line of its directive
    index: int  # its place among the branches opened


def logical_lines(text: str) -> Iterator[tuple[int, list[str], str]]:
    """Each logical line: the number of its first line, its physical lines and what they read joined."""
    physical: list[str] = []
    joined = ""
    for number, line in enumerate(text.split("\n"), 1):
        physical.append(line)
        joined += line
        if joined.rstrip().endswith("\\"):
            joined = joined.rstrip()[:-1]
            continue
        yield number - len(physical) + 1, physical, joined
        physical, joined = [], ""
    if physical:
        yield number - len(physical) + 1, physical, joined


def mark_branches(uncommented: str) -> tuple[str, list[Branch]]:
    """Put a marker after each conditional directive and name the branches that hold code of their own."""
    marked: list[str] = []
    directive_lines: list[int] = []  # of each branch, in the order the branches open
    holds_code: set[int] = set()
    enclosing: list[int] = []
    for first, physical, line in logical_lines(uncommented):
        marked += physical
        found = CONDITIONAL.match(line)
        directive = found[1] if found else ""
        if directive and not directive.startswith("if"):  # it closes the branch before it
            del enclosing[-1:]
        if directive and directive != "endif":
            enclosing.append(len(directive_lines))
            marked.append(f"{BRANCH_MARKER} {len(directive_lines)}")
            directive_lines.append(first)
        elif not directive and enclosing and line.strip() and not CODELESS_DIRECTIVE.match(line):
            holds_code.add(enclosing[-1])
    return "\n".join(marked), [Branch(directive_lines[index], index) for index in sorted(holds_code)]


def preprocessed(job: Job, marked: str) -> list[subprocess.CompletedProcess[bytes]]:
    """The marked text, standing in for the file, as each of the job's targets' preprocessor leaves it."""
    development = read_flags(job.root)
    with tempfile.TemporaryDirectory() as folder:
        copy = Path(folder) / Path(job.relative).name
        copy.write_text(marked, encoding="utf-8")
        return [programs.run([job.toolchain.clang, *compile_flags(job.root, job.relative, target, development),
                              "-iquote", (job.root / job.relative).parent, "-Wno-everything", "-E", copy],
                             job.toolchain.environment, kill_on_close=True)
                for target in job.targets]


def unreached_findings(job: Job, source: Source) -> list[Finding]:
    """A branch holding code that none of the job's targets compiles, which clang-tidy therefore never reads."""
    marked, branches = mark_branches(source.uncommented)
    if not branches:
        return []
    reached: set[int] = set()
    for done in preprocessed(job, marked):
        if done.returncode != 0:
            return [Finding(job.relative, 1, "clang-diagnostic-error", programs.text_of(done.stderr).strip())]
        output = programs.text_of(done.stdout)
        reached |= {int(index) for index in re.findall(rf"{BRANCH_MARKER} (\d+)", output)}
    message = "no target that read this file compiles this branch"
    return [Finding(job.relative, branch.line, UNREACHED_BRANCH_CHECK, message)
            for branch in branches if branch.index not in reached]


def tidy_findings(job: Job) -> list[Finding]:
    found: set[Finding] = set()
    development = read_flags(job.root)
    relative = job.relative
    for target in job.targets:
        command = [job.toolchain.clang_tidy, "--quiet", CUSTOM_CHECKS_FLAG, f"--config-file={job.root / TIDY_CONFIG}",
                   job.root / relative, "--", *compile_flags(job.root, relative, target, development)]
        done = programs.run(command, job.toolchain.environment, kill_on_close=True)
        output = programs.output_of(done)
        if CONFIGURATION_ERROR_LINE.search(output):
            raise Refusal(f"clang-tidy refused its configuration on {relative} for {target}: {output.strip()}")
        diagnostics = list(DIAGNOSTIC.finditer(output))
        finished = done.returncode == 0 or (done.returncode == ERRORS_EXIT_CODE and diagnostics)
        if not finished:
            raise Refusal(f"clang-tidy failed on {relative} for {target}, exit {done.returncode}: {output.strip()}")
        for diagnostic in diagnostics:
            path = relative_to_root(job.root, diagnostic["path"]) or diagnostic["path"]
            check = diagnostic["checks"].split(",")[0]
            found.add(Finding(path, int(diagnostic["line"]), check, diagnostic["message"]))
    return sorted(found)
