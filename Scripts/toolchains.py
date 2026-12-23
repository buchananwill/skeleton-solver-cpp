"""What every host's toolchain is held to: the record of it and the roots no path may leave.

Foundation decisions 42 to 44 and the LLVM 22 toolchain decisions. Nothing here reads the caller's PATH, compiler,
Unreal, AutoSDK or LLVM variables. `host_toolchain` finds this host's toolchain.
"""

from __future__ import annotations

import os
import posixpath
import re
import subprocess
from collections.abc import Callable, Mapping, Sequence
from pathlib import Path
from typing import NamedTuple

import hosts
import programs
from programs import Refusal

REPOSITORY = Path(__file__).resolve().parents[1]
LLVM_VARIABLE = "SKELETON_SOLVER_LLVM"  # the host's pinned root, given to CMake alone
GCC_VARIABLE = "SKELETON_SOLVER_GCC"  # and this its GCC's, for a Linux preset
OTHER_LINUX_LLVM = "/usr/lib/llvm-"  # how the path of a distribution's LLVM starts
Run = Callable[[Sequence[str | Path]], subprocess.CompletedProcess[bytes]]  # a program on the host that asks


class Toolchain(NamedTuple):
    environment: dict[str, str]
    installation: Path | None  # Visual Studio, which a Windows preset reads; None on a Linux host
    roots: tuple[Path, ...]  # where a path may lead
    clang: Path
    clang_format: Path
    clang_tidy: Path
    description: str  # what an operation prints of it


def spelling(path: str) -> str:
    """The one form in which two paths are compared as text: slashes, dots and case do not matter."""
    return posixpath.normpath(path.replace("\\", "/")).casefold()


def is_other_llvm(path: str, others: Sequence[str]) -> bool:
    """Whether a path, already resolved, begins with another LLVM's."""
    return any(spelling(path).startswith(spelling(other)) for other in others)


def refuse_other_llvm(path: str, others: Sequence[str]) -> None:
    if is_other_llvm(path, others):
        raise Refusal(f"inside another LLVM, not opened: {path}")


def reported_paths(report: str) -> list[str]:
    """The include directories and installation directory a `clang -v` report names; every configuration file it names
    is refused unless it lies where the host allows one (Linux workspace decision 22)."""
    searched = re.search(r"^#include <\.\.\.> search starts here:\n(.*?)^End of search list\.", report,
                         re.MULTILINE | re.DOTALL)
    if not searched:
        raise Refusal("clang reported no include search list")
    for configuration in re.findall(r"^(?:User |System )?[Cc]onfiguration file: (.+)$", report, re.MULTILINE):
        if not programs.is_inside(configuration.strip(), hosts.ROSTER.configuration_roots):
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


def require_version(tool: Path | str, run: Run, pin: str, question: str = "--version",
                    reading: Callable[[subprocess.CompletedProcess[bytes]], str] = reported_version) -> None:
    """The tool's answer to the question, as read, is exactly its pinned release."""
    done = run([tool, question])
    version = reading(done)
    if done.returncode != 0 or version != pin:
        raise Refusal(f"{tool} is version {version}, and the pin is {pin}")


def held_to_their_pins(tools: Sequence[tuple[Path, str]], environment: Mapping[str, str],
                       roots: Sequence[Path]) -> list[Path]:
    """Each tool, found inside the roots and asked its version against the pin beside it."""
    held = [programs.require_tool(tool, roots) for tool, _ in tools]
    for tool, pin in tools:
        require_version(tool, run_in(environment), pin)
    return held
