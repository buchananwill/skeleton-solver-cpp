"""Which files formatting and lint take, how they are read, and what the tree itself is refused for.

Lint decisions 45 and 48.
"""

from __future__ import annotations

import os
from collections.abc import Sequence
from pathlib import Path
from typing import NamedTuple

import programs
from programs import Refusal

PUBLIC_INCLUDE = "solver/include"  # the root of the headers a host includes
C_INTERFACE = "bindings/bevy/shim"  # the hand-written C interface the Bevy package calls (Bevy package decision 52)
VENDORED = "tests/third_party/googletest/"
SMOKE = "tests/smoke/unity_smoke.cpp"  # the unity build of every library source
UNITY_PROBE = "tests/probes/numeric_unity.cpp"  # loosens contraction by a pragma, as a host may
NOT_LINTED = frozenset({
    SMOKE,
    UNITY_PROBE,
    # Linted alone, a header holding only a macro for other files is -Wunused-macros.
    "solver/src/fusion_probe_definition.h",
    "tests/smoke/host_macros.h",
    "tests/probes/pun_field.cpp",
    "tests/probes/pun_parameter.cpp",
    "tests/probes/pun_missed_field.cpp",
    "tests/probes/planted_results_main.cpp",
    "tests/probes/planted_faults_main.cpp",
    # The gate's other planted defects.
    "tests/probes/planted_entry_main.cpp",
    "tests/probes/planted_import_definition.cpp",
    "tests/probes/planted_import_main.cpp",
    "tests/probes/planted_race.cpp",
    "tests/probes/planted_switch.cpp",
    "tests/probes/planted_try.cpp",
})
WINDOW_DIRECTORIES = ("demo/viewer/", "tests/viewer_check/")  # clang-tidy is `viewer check`'s
GUARD = "solver/src/fp_guard.h"
GUARD_END = "solver/src/fp_guard_end.h"
GUARDS = (GUARD, GUARD_END)
SUFFIXES = (".h", ".cpp")
OTHER_SUFFIXES = frozenset({".hpp", ".hh", ".hxx", ".h++", ".cc", ".cxx", ".c++", ".cp", ".cppm", ".ccm", ".cxxm",
                            ".c++m", ".ixx", ".inc", ".inl", ".ipp", ".tpp", ".tcc", ".txx"})
HOUSE_SUFFIXES_ONLY = "C++ files are .h and .cpp"
FORMAT_CONFIG = ".clang-format"
TIDY_CONFIG = ".clang-tidy"
DEVELOPMENT_FLAGS = "cmake/development_flags.json"
TOOL_CONFIGURATIONS = (FORMAT_CONFIG, TIDY_CONFIG)
LINT_INPUTS = (*TOOL_CONFIGURATIONS, DEVELOPMENT_FLAGS)  # what lint reads from the tree it judges
TOOL_CONFIGURATION_NAMES = frozenset({*TOOL_CONFIGURATIONS, "_clang-format", ".clang-format-ignore"})
SOURCE_CHECK_PREFIX = "source-"  # of each of foundation decision 34's checks
REFUSED_CONFIGURATION = "refused-configuration"
REFUSED_EXTENSION = "refused-extension"


class Finding(NamedTuple):
    path: str  # repository-relative, with forward slashes
    line: int
    check: str
    message: str


def in_solver(path: str) -> bool:
    return path.startswith("solver/")


def solver_files(listed: Sequence[str], suffix: str = "") -> list[str]:
    return [name for name in listed if in_solver(name) and name.endswith(suffix)]


def in_tests(path: str) -> bool:
    return path.startswith("tests/")


def in_window(path: str) -> bool:
    return path.startswith(WINDOW_DIRECTORIES)


def is_header(path: str) -> bool:
    return path.endswith(".h")


def listed_names(root: Path, *arguments: str) -> set[str]:
    """The names a git listing gives; the closed tree is left out even if an ignore rule were lost."""
    listed = programs.git(root, *arguments, "-z", "--", ".", f":(exclude,top){programs.CLOSED_TREE}")
    return {name for name in listed.split("\0") if name}


def listed_files(root: Path) -> list[str]:
    """Every tracked or unignored file that exists."""
    listed = listed_names(root, "ls-files", "--cached", "--others", "--exclude-standard")
    return sorted(name for name in listed if (root / name).is_file())


def is_cpp(path: str) -> bool:
    suffix = Path(path).suffix
    return suffix == ".C" or suffix.lower() in OTHER_SUFFIXES.union(SUFFIXES)  # `.c` alone is C


def has_house_suffix(path: str) -> bool:
    return Path(path).suffix in SUFFIXES


def house_files(names: Sequence[str]) -> list[str]:
    return [name for name in names if has_house_suffix(name)]


def cpp_files(listed: Sequence[str]) -> list[str]:
    return [name for name in listed if is_cpp(name) and not name.startswith(VENDORED)]


def relative_to_root(root: Path, path: str | Path) -> str | None:
    real = Path(os.path.realpath(path))
    real_root = Path(os.path.realpath(root))
    return real.relative_to(real_root).as_posix() if real.is_relative_to(real_root) else None


def covers(root: Path, path: str | Path) -> bool:
    """Whether the path names a C++ file that formatting and lint take."""
    return relative_to_root(root, path) in cpp_files(listed_files(root))


def at_or_beneath(covered: Sequence[str], name: str) -> list[str]:
    prefix = "" if name == "." else f"{name}/"
    return [file for file in covered if file == name or file.startswith(prefix)]


def select(root: Path, covered: Sequence[str], paths: Sequence[str]) -> list[str]:
    """The covered files the paths name, a directory naming those beneath it; all of them for no paths."""
    if not paths:
        return list(covered)
    selected: set[str] = set()
    for path in paths:
        name = relative_to_root(root, path)
        named = [] if name is None else at_or_beneath(covered, name)
        if not named:
            raise Refusal(f"no covered C++ file at: {path}")
        selected.update(named)
    return sorted(selected)


def tree_findings(listed: Sequence[str]) -> list[Finding]:
    configs = [Finding(name, 1, REFUSED_CONFIGURATION, "only the two root configurations may exist")
               for name in listed
               if Path(name).name.lower() in TOOL_CONFIGURATION_NAMES and name not in TOOL_CONFIGURATIONS]
    extensions = [Finding(name, 1, REFUSED_EXTENSION, HOUSE_SUFFIXES_ONLY)
                  for name in cpp_files(listed) if not has_house_suffix(name)]
    return configs + extensions


def read_source(path: Path) -> str:
    """The text as the rules read it: without a byte-order mark, its line endings translated."""
    return path.read_text(encoding="utf-8-sig", errors="replace")
