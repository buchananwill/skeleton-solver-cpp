"""Which presets each host runs and what it closes on, and the operations it refuses (Linux workspace decisions 14, 15,
17 and 18). `hosts` chooses between them.
"""

from __future__ import annotations

from collections.abc import Mapping
from typing import NamedTuple

PRESETS = (
    "windows_msvc", "windows_clang", "linux_gcc", "linux_clang", "windows_msvc_fma", "windows_clang_fma",
    "windows_clang_sanitised", "linux_gcc_fma", "linux_clang_fma", "linux_clang_sanitised", "linux_arm64_gcc",
    "linux_arm64_clang", "windows_msvc_exceptions_rtti", "linux_gcc_exceptions_rtti", "windows_clang_exceptions_rtti",
)


class Roster(NamedTuple):
    presets: tuple[str, ...]  # those of `PRESETS` this host runs
    closing: tuple[str, ...]  # `verify`'s
    reference: str  # whose pictures the others must equal, and which `render` builds
    viewer: str  # the window's, in neither `PRESETS` nor the closing presets
    refused_operations: Mapping[str, str]  # why this host does not perform each


WINDOWS = Roster(
    presets=PRESETS,
    closing=("windows_clang_sanitised", "windows_msvc", "linux_gcc_fma"),
    reference="windows_msvc",
    viewer="windows_viewer",
    refused_operations={"provision": "provision builds the Linux workspace's toolchain, and runs on that host alone"},
)
WORKSPACE = Roster(
    presets=("linux_gcc", "linux_gcc_fma", "linux_gcc_exceptions_rtti", "linux_clang", "linux_clang_fma",
             "linux_clang_sanitised"),
    closing=("linux_clang_sanitised", "linux_gcc", "linux_gcc_fma"),
    reference="linux_gcc",
    viewer="linux_viewer",
    refused_operations={"gate": "the gate runs on Windows with WSL, and a merge to main needs it there"},
)
