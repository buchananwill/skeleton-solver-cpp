"""Reading a CMake cache: its entries, and the tools among them that must be held to the allowed roots
(foundation decision 44), and the compilers CMake recorded beside it (LLVM 22 toolchain decision 17).
"""

from __future__ import annotations

import re
from pathlib import Path
from typing import NamedTuple

CACHE_NAME = "CMakeCache.txt"
CXX_COMPILER = "CMAKE_CXX_COMPILER"  # the cache entry that holds the compiler
C_COMPILER = "CMAKE_C_COMPILER"  # and the C compiler, where a preset builds C
COMPILER_RECORD = "CMakeCXXCompiler.cmake"  # under CMakeFiles/<version>/; the compiler CMake builds with
CACHED_TOOLS = re.compile(r"CMAKE_((C|CXX|ASM|RC)_COMPILER(_AR|_RANLIB|_LAUNCHER)?"
                          r"|(C|CXX)_(CLANG_TIDY|CPPCHECK|CPPLINT|INCLUDE_WHAT_YOU_USE|LINKER_LAUNCHER)"
                          r"|LINKER|AR|RANLIB|NM|OBJCOPY|OBJDUMP|STRIP|READELF|ADDR2LINE|DLLTOOL|GCOV|MT"
                          r"|MAKE_PROGRAM|COMMAND|CTEST_COMMAND|CPACK_COMMAND|CROSSCOMPILING_EMULATOR)")
RECORDED_COMPILER = re.compile(r'^set\(CMAKE_CXX_COMPILER "([^"]*)"\)$', re.MULTILINE)
CACHE_ENTRY = re.compile(r"(?P<name>[A-Za-z0-9_]+):(?P<kind>[A-Z]+)=(?P<value>.*)")
NO_TOOL = ":"  # what CMake caches for a tool the platform has no use for, as CMAKE_RANLIB under MSVC
NOT_FOUND = "NOTFOUND"  # how CMake's value for a tool it looked for and did not find ends


class CacheEntry(NamedTuple):
    name: str
    kind: str
    value: str


class ToolPath(NamedTuple):
    name: str  # of the cache entry or the record that holds it
    value: str


def cache_entries(cache: Path) -> list[CacheEntry]:
    lines = cache.read_text(encoding="utf-8", errors="replace").splitlines()
    return [CacheEntry(**found.groupdict()) for found in map(CACHE_ENTRY.fullmatch, lines) if found]


def entry_value(cache: Path, name: str, default: str) -> str:
    return {entry.name: entry.value for entry in cache_entries(cache)}.get(name, default)


def is_placeholder(value: str) -> bool:
    return value in ("", NO_TOOL) or value.endswith(NOT_FOUND)


def names_a_tool(entry: CacheEntry) -> bool:
    is_listed = CACHED_TOOLS.fullmatch(entry.name) is not None
    # CMake finds tools of its own that the list does not foresee, and caches each as a path to a file.
    is_cmake_file = entry.kind == "FILEPATH" and entry.name.startswith("CMAKE_")
    return (is_listed or is_cmake_file) and not is_placeholder(entry.value)


def cached_tools(cache: Path) -> list[ToolPath]:
    """Each tool the cache names, its value cut to the program: a launcher's or an emulator's value is a list."""
    return [ToolPath(entry.name, entry.value.split(";")[0]) for entry in cache_entries(cache) if names_a_tool(entry)]


def recorded_compilers(directory: Path) -> list[str]:
    """Each record's CMAKE_CXX_COMPILER, and an empty value for a record that sets none: CMake builds with the recorded
    compiler, which a reconfigure may not update."""
    records = sorted((directory / "CMakeFiles").glob(f"*/{COMPILER_RECORD}"))
    found = [[each[1] for each in RECORDED_COMPILER.finditer(record.read_text(encoding="utf-8", errors="replace"))]
             for record in records]
    return [value for values in found for value in values or [""]]


def named_tools(cache: Path) -> list[ToolPath]:
    """The tools the cache names and the compilers recorded beside it, which CMake builds with."""
    recorded = [ToolPath(COMPILER_RECORD, value) for value in recorded_compilers(cache.parent)]
    return [*cached_tools(cache), *recorded]
