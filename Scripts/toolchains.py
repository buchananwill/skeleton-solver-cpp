"""What every host's toolchain is held to: the record of it, its pins, the roots no path may leave, and the verdicts every
operation shares.

Foundation decisions 42 to 44 and the LLVM 22 toolchain decisions. Nothing here reads the caller's PATH, compiler,
Unreal, AutoSDK or LLVM variables. `resolve` finds this host's toolchain, through the module `hosts` names.
"""

from __future__ import annotations

import importlib
import os
import posixpath
import re
import subprocess
from collections.abc import Callable, Mapping, Sequence
from enum import Enum
from pathlib import Path
from typing import NamedTuple

import hosts
import programs
import toolchain_layout
from programs import Refusal

REPOSITORY = Path(__file__).resolve().parents[1]
LLVM_VERSION = toolchain_layout.LLVM_VERSION
LLVM_VARIABLE = "SKELETON_SOLVER_LLVM"  # the host's pinned root, given to CMake alone
GCC_VARIABLE = "SKELETON_SOLVER_GCC"  # and this its GCC's, for a Linux preset
VISUAL_STUDIO_LLVM = Path("VC") / "Tools" / "Llvm"  # under the installation: another LLVM
OTHER_LINUX_LLVM = "/usr/lib/llvm-"  # how the path of a distribution's LLVM starts
Run = Callable[[Sequence[str | Path]], subprocess.CompletedProcess[bytes]]  # a program on the host that asks


class Verdict(Enum):
    """What an operation says of itself; the value is its exit code."""

    PASS = 0
    FAIL = 1
    INCOMPLETE = 2


def worst(verdicts: Sequence[Verdict]) -> Verdict:
    """FAIL outranks INCOMPLETE, which outranks PASS (foundation decision 27)."""
    return next((each for each in (Verdict.FAIL, Verdict.INCOMPLETE) if each in verdicts), Verdict.PASS)


def verdict_of(exit_code: int) -> Verdict:
    """The verdict a program's exit code is: its own for 0 to 2, and FAIL for any other."""
    return Verdict(exit_code) if exit_code in {each.value for each in Verdict} else Verdict.FAIL


class Toolchain(NamedTuple):
    environment: dict[str, str]
    installation: Path  # where it came from: Visual Studio, or the provisioned toolchain
    roots: tuple[Path, ...]  # where a path may lead
    clang: Path
    clang_format: Path
    clang_tidy: Path
    description: str  # what an operation prints of it


# -- reach -------------------------------------------------------------------------------------------------------------


def windows_other_llvms(installation: Path) -> list[str]:
    """Visual Studio's LLVM, links followed, as the one other LLVM a Windows path may lead into."""
    return [os.path.realpath(installation / VISUAL_STUDIO_LLVM)]


def spelling(path: str) -> str:
    """The one form in which two paths are compared as text: slashes, dots and case do not matter."""
    return posixpath.normpath(path.replace("\\", "/")).casefold()


def is_other_llvm(path: str, others: Sequence[str]) -> bool:
    """Whether a path, already resolved, begins with another LLVM's."""
    return any(spelling(path).startswith(spelling(other)) for other in others)


def refuse_other_llvm(path: str, others: Sequence[str]) -> None:
    if is_other_llvm(path, others):
        raise Refusal(f"inside another LLVM, not opened: {path}")


# -- what clang says -----------------------------------------------------------------------------------------------


def reported_paths(report: str) -> list[str]:
    """The include directories and installation directory a `clang -v` report names; every configuration file it names
    is refused unless it lies where the host allows one (Linux workspace decision 22)."""
    searched = re.search(r"^#include <\.\.\.> search starts here:\n(.*?)^End of search list\.", report,
                         re.MULTILINE | re.DOTALL)
    if not searched:
        raise Refusal("clang reported no include search list")
    for configuration in re.findall(r"^(?:User |System )?[Cc]onfiguration file: (.+)$", report, re.MULTILINE):
        if not programs.is_inside(configuration.strip(), hosts.LINUX_SIDE.configuration_roots):
            raise Refusal(f"clang reported a configuration file, which would change every build: "
                          f"{configuration.strip()}")
    named = re.findall(r"^InstalledDir: (.+)$", report, re.MULTILINE)
    return [line.strip() for line in searched[1].splitlines()] + [path.strip() for path in named]


def run_in(environment: Mapping[str, str]) -> Run:
    """Programs run on this host, in this environment."""

    def run(command: Sequence[str | Path]) -> subprocess.CompletedProcess[bytes]:
        return programs.run(command, environment)

    return run


def clang_reported_paths(clang: Path | str, run: Run, targets: Sequence[str], source: str) -> list[str]:
    """The resource directory and what `clang -v` names for each target, from the host's own run of the compiler."""
    resource = run([clang, "-print-resource-dir"])
    programs.require_succeeded("clang -print-resource-dir", resource)
    paths = [programs.text_of(resource.stdout).strip()]
    for target in targets:
        report = run([clang, f"--target={target}", "-v", "-E", "-x", "c++", source])
        programs.require_succeeded(f"clang -v for {target}", report)
        paths += reported_paths(programs.text_of(report.stderr))
    return paths


def checked_clang_reports(clang: Path, environment: Mapping[str, str], roots: Sequence[Path], others: Sequence[str],
                          targets: Sequence[str], source: str) -> list[str]:
    """What clang reports for each target, each path inside the roots and, links followed, in no other LLVM."""
    paths = clang_reported_paths(clang, run_in(environment), targets, source)
    for path in paths:
        programs.require_inside(path, roots)
        refuse_other_llvm(os.path.realpath(path), others)
    return paths


def reported_version(done: subprocess.CompletedProcess[bytes]) -> str:
    found = re.search(r"version (\S+)", programs.text_of(done.stdout))
    return found[1] if found else "none"


def require_version(tool: Path | str, run: Run, pin: str) -> None:
    """The answer of `<tool> --version` is exactly its pinned release."""
    done = run([tool, "--version"])
    version = reported_version(done)
    if done.returncode != 0 or version != pin:
        raise Refusal(f"{tool} is version {version}, and the pin is {pin}")


# -- the toolchain -----------------------------------------------------------------------------------------------------


def held_to_their_pins(tools: Sequence[tuple[Path, str]], environment: Mapping[str, str],
                       roots: Sequence[Path]) -> list[Path]:
    """Each tool, found inside the roots and asked its version against the pin beside it."""
    held = [programs.require_tool(tool, roots) for tool, _ in tools]
    for tool, pin in tools:
        require_version(tool, run_in(environment), pin)
    return held


def with_git_required(toolchain: Toolchain) -> Toolchain:
    """The toolchain a host found, once Git is known to be where it belongs."""
    programs.require_tool(programs.GIT, [programs.GIT_ROOT])
    return toolchain


def resolve() -> Toolchain:
    return importlib.import_module(hosts.TOOLCHAIN_RESOLVER).resolve()
