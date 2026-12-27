"""Which host this is, and the answer to everything that differs by it (Linux workspace decision 1).

The one module that asks. Three records hold what differs, with both hosts' instances importable on either host: a
`Roster` is the presets and refusals, a `LinuxSide` where a Linux preset's tools are, and a `LintHost` what lint reads.
The end of this file chooses this host's, with `host_api`, the operating system's twin, and `TOOLCHAIN_RESOLVER`, the
module whose `resolve` finds this host's toolchain and which `host_toolchain` alone imports.
"""

from __future__ import annotations

import sys
from collections.abc import Mapping
from pathlib import Path
from typing import NamedTuple

from toolchain_layout import (IMGUI_SOURCE, LINUX_TARGETS, LLVM_VERSION, ORACLE_RUNTIME_FOLDER,
                              PROVISIONED_CLANG_VERSION, PROVISIONED_GCC_VERSION, SDL_SOURCE, TOOLCHAIN_FOLDER,
                              TOOLCHAIN_VARIABLE, USR, X64_TARGET, conda_triple)

IS_WINDOWS = sys.platform == "win32"

PRESETS = (
    "windows_msvc", "windows_clang", "linux_gcc", "linux_clang", "windows_msvc_fma", "windows_clang_fma",
    "windows_clang_sanitised", "linux_gcc_fma", "linux_clang_fma", "linux_clang_sanitised", "linux_arm64_gcc",
    "linux_arm64_clang", "windows_msvc_exceptions_rtti", "linux_gcc_exceptions_rtti", "windows_clang_exceptions_rtti",
)
SANITISED_PRESETS = ("windows_clang_sanitised", "linux_clang_sanitised")  # Debug, and no parity check (SSC.D651)
WINDOW_VARIABLES = ("DISPLAY", "XAUTHORITY", "XDG_RUNTIME_DIR")  # what a window needs on a Linux host (decision 19)
WINDOWS_TARGETS = ("x86_64-pc-windows-msvc", "aarch64-pc-windows-msvc")


class Roster(NamedTuple):
    """Which presets a host runs and what it closes on, and what it refuses (decisions 13, 14, 15, 17, 18, 19, 22)."""

    presets: tuple[str, ...]  # those of `PRESETS` this host runs
    closing: tuple[str, ...]  # `verify`'s
    reference: str  # whose pictures the others must equal, and which `render` builds
    viewer: str  # the window's, in neither `PRESETS` nor the closing presets
    refused_operations: Mapping[str, str]  # why this host does not perform each
    substitutes_window_pins: bool  # whether the viewer builds other sources than `demo/third_party` pins
    window_variables: tuple[str, ...]  # what a window takes from the caller's environment
    configuration_roots: tuple[Path, ...]  # where clang may read a configuration file


WINDOWS_ROSTER = Roster(
    presets=PRESETS,
    closing=("windows_clang_sanitised", "windows_msvc", "linux_gcc_fma"),
    reference="windows_msvc",
    viewer="windows_viewer",
    refused_operations={"provision": "provision builds the Linux workspace's toolchain and the oracle's runtime, and "
                                     "runs on that host alone"},
    substitutes_window_pins=False,
    window_variables=(),
    configuration_roots=(),
)


def workspace_roster(root: Path) -> Roster:
    """A Linux host, with what `provision` built at `root`."""
    return Roster(
        presets=("linux_gcc", "linux_gcc_fma", "linux_gcc_exceptions_rtti", "linux_clang", "linux_clang_fma",
                 "linux_clang_sanitised"),
        closing=("linux_clang_sanitised", "linux_gcc", "linux_gcc_fma"),
        reference="linux_gcc",
        viewer="linux_viewer",
        refused_operations={"gate": "the gate runs on Windows with WSL, and a merge to main needs it there"},
        substitutes_window_pins=True,
        window_variables=WINDOW_VARIABLES,
        configuration_roots=(root,),
    )


class LinuxSide(NamedTuple):
    """Where a Linux preset's tools are and what they must be, in WSL or provisioned (decisions 12, 16 and 22)."""

    root: str  # the pinned LLVM under WSL; the whole provisioned toolchain on a Linux host
    gcc_bin: str  # where `g++` and `gcc` are
    clang_version: str  # of the Linux presets' compiler
    gcc_version: str | None  # the pin of the presets' GCC, None where the distribution's GCC is taken as it is
    clang_targets: tuple[str, ...]  # what a Linux preset's compiler is asked about
    tool_roots: tuple[str, ...]  # where a cached tool may lie
    compiler_roots: tuple[str, ...]  # where the compiler's reported paths may lead
    path_resolver: str  # what a refusal names, where cached tool paths cannot be resolved
    viewer_variables: Mapping[str, str]  # what CMake alone is given beyond the two compilers' roots

    def tool(self, name: str) -> str:
        return f"{self.root}/bin/{name}"

    def gcc_tool(self, name: str) -> str:
        return f"{self.gcc_bin}/{name}"


WSL_SIDE = LinuxSide(
    root=f"/usr/local/lib/llvm-{LLVM_VERSION}",
    gcc_bin=f"{USR}/bin",
    clang_version=LLVM_VERSION,
    gcc_version=None,
    clang_targets=LINUX_TARGETS,
    tool_roots=(USR,),
    compiler_roots=(USR,),
    path_resolver="WSL",
    viewer_variables={},
)


def provisioned_side(root: Path) -> LinuxSide:
    """What `provision` built at `root`."""
    written = root.as_posix()
    return LinuxSide(
        root=written,
        gcc_bin=f"{written}/bin",
        clang_version=PROVISIONED_CLANG_VERSION,
        gcc_version=PROVISIONED_GCC_VERSION,
        clang_targets=(conda_triple(X64_TARGET),),
        tool_roots=(USR, written),
        compiler_roots=(written,),
        path_resolver="realpath",
        viewer_variables={TOOLCHAIN_VARIABLE: written},
    )


class WindowSources(NamedTuple):
    sdl: Path
    imgui: Path
    provisioned_at: Path | None  # where they stand in place of the pins, None where a build fetched them into the tree


class LintHost(NamedTuple):
    """What lint reads on a host: its two targets and the window's sources (decisions 13, 20 and 21; SSC.D526)."""

    target_flags: Mapping[str, tuple[str, ...]]  # each target, and what it reads against beyond the compiler's search
    window_sources: WindowSources
    applies_linux_only_waivers: bool

    @property
    def targets(self) -> tuple[str, ...]:
        return tuple(self.target_flags)


FETCHED = Path("build") / WINDOWS_ROSTER.viewer / "_deps"  # named for what demo/third_party declares
WINDOWS_LINT = LintHost(
    target_flags={target: () for target in WINDOWS_TARGETS},
    window_sources=WindowSources(sdl=FETCHED / "sdl3-src", imgui=FETCHED / "imgui-src", provisioned_at=None),
    applies_linux_only_waivers=False,
)


def provisioned_target_flags(root: Path, target: str) -> tuple[str, ...]:
    """The target's provisioned sysroot and GCC, whose conda triple clang-tidy's wheel does not search for."""
    triple = conda_triple(target)
    return (f"--sysroot={root.as_posix()}/{triple}/sysroot",
            f"--gcc-install-dir={root.as_posix()}/lib/gcc/{triple}/{PROVISIONED_GCC_VERSION}")


def provisioned_lint(root: Path) -> LintHost:
    """Lint on a Linux host, which reads against what `provision` built at `root`."""
    return LintHost(
        target_flags={target: provisioned_target_flags(root, target) for target in LINUX_TARGETS},
        window_sources=WindowSources(sdl=SDL_SOURCE, imgui=IMGUI_SOURCE, provisioned_at=root),
        applies_linux_only_waivers=True,
    )


if IS_WINDOWS:
    import windows_api as host_api

    ROSTER = WINDOWS_ROSTER
    LINUX_SIDE = WSL_SIDE
    LINT = WINDOWS_LINT
    TOOLCHAIN_RESOLVER = "toolchain_windows"
else:
    import posix_api as host_api

    PROVISIONED_ROOT = host_api.profile_directory() / TOOLCHAIN_FOLDER
    ROSTER = workspace_roster(PROVISIONED_ROOT)
    LINUX_SIDE = provisioned_side(PROVISIONED_ROOT)
    LINT = provisioned_lint(PROVISIONED_ROOT)
    TOOLCHAIN_RESOLVER = "toolchain_provisioned"
    ORACLE_RUNTIME_ROOT = host_api.profile_directory() / ORACLE_RUNTIME_FOLDER
