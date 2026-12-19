"""What a preset's compiler and cached tools must be before and after CMake configures: inside the allowed roots,
outside every other LLVM, and for a clang preset the pinned compiler (foundation decision 44; LLVM 22 toolchain
decisions 17 to 19 and 22).
"""

from __future__ import annotations

import os
from collections.abc import Sequence
from pathlib import Path
from typing import NamedTuple

import cmake_cache
import programs
import stages
import toolchains
from cmake_cache import ToolPath
from programs import Refusal
from stages import LINUX_ROOT, Session

LINUX_TARGETS = ("x86_64-linux-gnu", "aarch64-linux-gnu")
CXX_COMPILER = "CMAKE_CXX_COMPILER"


class HeldTool(NamedTuple):
    tool: ToolPath
    resolved: str  # links followed


def expected_compiler(session: Session) -> str | None:
    """The pinned clang++ of a clang preset, and None where the preset is not clang."""
    if not stages.is_clang(session):
        return None
    if stages.is_linux(session):
        return toolchains.linux_llvm_tool("clang++")
    return toolchains.windows_llvm_tool("clang++").as_posix()


def other_llvms(session: Session) -> list[str]:
    if stages.is_linux(session):
        return [toolchains.OTHER_LINUX_LLVM]
    return toolchains.windows_other_llvms(session.toolchain.installation)


def require_cached_path(session: Session, name: str, value: str) -> None:
    if not value:
        raise Refusal(f"{name} names no tool")
    if stages.is_linux(session):
        roots = [LINUX_ROOT, stages.wsl_path(stages.REPOSITORY)]
        stages.require_inside_linux(f"{name} is {value}", value, roots)
    elif not os.path.isabs(value):
        raise Refusal(f"relative path in the cache: {name} is {value}")
    else:
        programs.require_inside(value, session.toolchain.roots)


def held_tools(session: Session, cache: Path) -> list[HeldTool]:
    """Each tool the cache and its records name, held to the roots as spelt and again with links followed (decision 44).
    Links are followed only for paths already inside, so that what lies outside is never opened."""
    tools = cmake_cache.named_tools(cache)
    for tool in tools:
        require_cached_path(session, tool.name, tool.value)
    resolved = stages.resolved_paths(session, [tool.value for tool in tools])
    if stages.is_linux(session):
        for tool, each in zip(tools, resolved):
            require_cached_path(session, tool.name, each)
    return [HeldTool(tool, each) for tool, each in zip(tools, resolved)]


def pinned_compiler_problems(session: Session, cache: Path, held: Sequence[HeldTool]) -> list[str]:
    """Each way the cached compiler and the recorded ones fall short of the pinned compiler, links followed."""
    expected = expected_compiler(session)
    if expected is None:
        return []
    cached = [each for each in held if each.tool.name == CXX_COMPILER]
    recorded = [each for each in held if each.tool.name == cmake_cache.COMPILER_RECORD]
    problems = [] if cached else ["the cache names no compiler"]
    if not recorded:
        problems.append(f"no {cmake_cache.COMPILER_RECORD} under {cache.parent}")
    (pinned,) = stages.resolved_paths(session, [expected])
    return problems + [f"{each.tool.value} is not the pinned compiler {expected}"
                       for each in (*cached, *recorded) if each.resolved != pinned]


def needs_fresh_configure(session: Session, cache: Path) -> bool:
    """A clang preset's cache whose recorded or cached compiler is missing or is not the pinned one is configured
    afresh: changing the compiler of an existing cache could lose its variables. A cache that leaves the roots is
    refused, whatever its compiler."""
    return bool(pinned_compiler_problems(session, cache, held_tools(session, cache)))


def check_configured(session: Session, cache: Path) -> None:
    """What CMake wrote is refused unless every tool is inside the roots and no other LLVM's, and a clang preset's
    compilers are the pinned one. An old cache is not held to the other LLVMs: `needs_fresh_configure` replaces it."""
    held = held_tools(session, cache)
    others = other_llvms(session)
    for each in held:
        toolchains.refuse_other_llvm(each.resolved, others)
    problems = pinned_compiler_problems(session, cache, held)
    if problems:
        raise Refusal(f"{session.preset} is not configured with the pinned compiler: {'; '.join(problems)}")


def require_linux_clang(session: Session) -> None:
    """The pinned install's clang passes in WSL the checks that Windows clang passes: its version, and its resource and
    search paths inside /usr, links followed, none inside another LLVM and no configuration file among them."""

    def run(command: Sequence[str | Path]) -> stages.Done:
        return stages.run_wsl([str(word) for word in command], {})

    clang = toolchains.linux_llvm_tool("clang++")
    toolchains.require_version(clang, run)
    paths = toolchains.clang_reported_paths(clang, run, LINUX_TARGETS, "/dev/null")
    for path in paths:
        stages.require_inside_linux(path, path, [LINUX_ROOT])
    others = other_llvms(session)
    for resolved in stages.resolved_in_wsl(paths):
        stages.require_inside_linux(resolved, resolved, [LINUX_ROOT])
        toolchains.refuse_other_llvm(resolved, others)
