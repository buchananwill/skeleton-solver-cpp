"""What a preset's compiler and cached tools must be before and after CMake configures: inside the allowed roots,
outside every other LLVM, and where the host pins a preset's compiler that compiler (foundation decision 44; LLVM 22
toolchain decisions 17 to 19 and 22; Linux workspace decision 8).
"""

from __future__ import annotations

import os
import posixpath
from collections.abc import Sequence
from pathlib import Path
from typing import NamedTuple

import cmake_cache
import hosts
import programs
import sessions
import toolchains
from cmake_cache import ToolPath
from programs import Refusal
from sessions import Session

REPORT_SOURCE = "/dev/null"  # what a Linux preset's compiler is asked to read, to report its search


class HeldTool(NamedTuple):
    tool: ToolPath
    resolved: str  # links followed; empty for a tool with no path


def expected_compiler(session: Session) -> str | None:
    """The pinned clang++ of a clang preset, the pinned g++ of a Linux preset where the host pins one, and otherwise
    None (Linux workspace decision 8)."""
    if sessions.is_clang(session):
        return sessions.pinned_llvm_tool(session, "clang++")
    if sessions.is_linux(session) and hosts.LINUX_SIDE.gcc_version is not None:
        return hosts.LINUX_SIDE.gcc_tool("g++")
    return None


def expected_c_compiler(session: Session) -> str | None:
    """The pinned gcc of a GCC preset where the host pins one, and otherwise None: only the viewer's preset builds C."""
    if sessions.is_linux(session) and not sessions.is_clang(session) and hosts.LINUX_SIDE.gcc_version is not None:
        return hosts.LINUX_SIDE.gcc_tool("gcc")
    return None


def other_llvms(session: Session) -> list[str]:
    if sessions.is_linux(session):
        return [toolchains.OTHER_LINUX_LLVM]
    return hosts.host_api.windows_other_llvms(session.toolchain.installation)


def is_inside_linux(value: str, roots: Sequence[str]) -> bool:
    normal = posixpath.normpath(value)
    return posixpath.isabs(value) and any(normal == root or normal.startswith(f"{root}/") for root in roots)


def require_inside_linux(value: str, roots: Sequence[str]) -> None:
    """`programs.require_inside` for a path a Linux preset's programs read, from either host: on the text alone."""
    if not is_inside_linux(value, roots):
        raise Refusal(f"outside the allowed roots, not opened: {value}")


def resolved_in_linux(values: Sequence[str]) -> list[str]:
    """The values with their links followed, by `realpath` (which opens nothing); run on values already inside."""
    done = sessions.run_linux(["realpath", "-m", "--", *values])
    resolved = programs.text_of(done.stdout).splitlines()
    if done.returncode != 0 or len(resolved) != len(values):
        raise Refusal(f"{hosts.LINUX_SIDE.path_resolver} could not resolve the cached tool paths")
    return resolved


def resolved_paths(session: Session, values: Sequence[str]) -> list[str]:
    """The values with their links followed, to be compared: by `realpath` for a Linux preset, and in Windows by its
    own, in the one spelling that paths are compared in as text."""
    if not values:
        return []
    if sessions.is_linux(session):
        return resolved_in_linux(values)
    return [toolchains.spelling(os.path.realpath(value)) for value in values]


def require_cached_path(session: Session, name: str, value: str) -> None:
    if sessions.is_linux(session):
        require_inside_linux(value, sessions.linux_tool_roots())
    elif not os.path.isabs(value):
        raise Refusal(f"relative path in the cache: {name} is {value}")
    else:
        programs.require_inside(value, session.toolchain.roots)


def held_tools(session: Session, cache: Path) -> list[HeldTool]:
    """Each tool the cache and its records name, refused unless inside the roots as spelt and again with links followed
    (decision 44), and a record that names no compiler as a tool with no path. Links are followed only for paths
    already inside, so that what lies outside is never opened."""
    named = cmake_cache.named_tools(cache)
    pathless = [HeldTool(tool, "") for tool in named if not tool.value]
    tools = [tool for tool in named if tool.value]
    for tool in tools:
        require_cached_path(session, tool.name, tool.value)
    resolved = resolved_paths(session, [tool.value for tool in tools])
    if sessions.is_linux(session):
        for tool, each in zip(tools, resolved):
            require_cached_path(session, tool.name, each)
    return [*(HeldTool(tool, each) for tool, each in zip(tools, resolved)), *pathless]


def shown(held: HeldTool) -> str:
    return held.tool.value or f"{held.tool.name} naming no compiler"


def pinned_compiler_problems(session: Session, cache: Path, held: Sequence[HeldTool]) -> list[str]:
    """Each way the cached compiler and the recorded ones fall short of the pinned compiler, links followed."""
    expected = expected_compiler(session)
    if expected is None:
        return []
    cached = [each for each in held if each.tool.name == cmake_cache.CXX_COMPILER]
    recorded = [each for each in held if each.tool.name == cmake_cache.COMPILER_RECORD]
    problems = [] if cached else ["the cache names no compiler"]
    if not recorded:
        problems.append(f"no {cmake_cache.COMPILER_RECORD} under {cache.parent}")
    (pinned,) = resolved_paths(session, [expected])
    return [*problems, *(f"{shown(each)} is not the pinned compiler {expected}"
                         for each in (*cached, *recorded) if each.resolved != pinned),
            *pinned_c_compiler_problems(session, held)]


def pinned_c_compiler_problems(session: Session, held: Sequence[HeldTool]) -> list[str]:
    """The cached C compiler against the pinned one, where a preset caches one and the host pins it."""
    expected = expected_c_compiler(session)
    cached = [each for each in held if each.tool.name == cmake_cache.C_COMPILER]
    if expected is None or not cached:
        return []
    (pinned,) = resolved_paths(session, [expected])
    return [f"{shown(each)} is not the pinned compiler {expected}" for each in cached if each.resolved != pinned]


def needs_fresh_configure(session: Session, cache: Path, held: Sequence[HeldTool]) -> bool:
    """A preset whose recorded or cached compiler is missing or is not the pin, where its host pins one, is configured
    afresh: changing the compiler of an existing cache could lose its variables."""
    return bool(pinned_compiler_problems(session, cache, held))


def check_configured(session: Session, cache: Path) -> None:
    """What CMake wrote is refused unless every tool is inside the roots and no other LLVM's, and a preset's compilers
    are the pinned ones, where its host pins them."""
    held = held_tools(session, cache)
    others = other_llvms(session)
    for each in held:
        toolchains.refuse_other_llvm(each.resolved, others)
    problems = pinned_compiler_problems(session, cache, held)
    if problems:
        raise Refusal(f"{session.preset} is not configured with the pinned compiler: {'; '.join(problems)}")


def require_linux_clang() -> None:
    """The pinned clang passes on its Linux host the checks that Windows clang passes: its version, and its resource
    and search paths inside the host's roots, links followed, none inside another LLVM, and no configuration file among
    them unless the provisioned toolchain's."""
    side = hosts.LINUX_SIDE
    clang = side.tool("clang++")
    toolchains.require_version(clang, sessions.run_linux, side.clang_version)
    paths = toolchains.clang_reported_paths(clang, sessions.run_linux, side.clang_targets, REPORT_SOURCE)
    for path in paths:
        require_inside_linux(path, side.compiler_roots)
    for resolved in resolved_in_linux(paths):
        require_inside_linux(resolved, side.compiler_roots)
        toolchains.refuse_other_llvm(resolved, [toolchains.OTHER_LINUX_LLVM])
