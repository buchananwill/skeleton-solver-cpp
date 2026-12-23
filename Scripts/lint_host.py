"""What lint reads on each host: its two targets, the window's sources and the samples that only one host's headers raise
(Linux workspace decisions 13, 20 and 21; SSC.D526). `hosts` chooses between them.
"""

from __future__ import annotations

from collections.abc import Mapping
from pathlib import Path
from typing import NamedTuple

import host_roster
from toolchain_layout import IMGUI_SOURCE, LINUX_TARGETS, PROVISIONED_GCC_VERSION, SDL_SOURCE, conda_triple

WINDOWS_TARGETS = ("x86_64-pc-windows-msvc", "aarch64-pc-windows-msvc")
FETCHED = Path("build") / host_roster.WINDOWS.viewer / "_deps"  # named for what demo/third_party declares


class WindowSources(NamedTuple):
    sdl: Path
    imgui: Path
    provisioned_at: Path | None  # where they stand in place of the pins, None where a build fetched them into the tree


class LintHost(NamedTuple):
    targets: tuple[str, ...]
    target_flags: Mapping[str, tuple[str, ...]]  # what each target reads against beyond the compiler's own search
    window_sources: WindowSources
    applies_linux_only_waivers: bool
    promoting_sample: str  # a float promoted by a math function, as this host's headers let it be
    other_host_sample: str  # a branch that only the other host's targets compile


WINDOWS = LintHost(
    targets=WINDOWS_TARGETS,
    target_flags={target: () for target in WINDOWS_TARGETS},
    window_sources=WindowSources(sdl=FETCHED / "sdl3-src", imgui=FETCHED / "imgui-src", provisioned_at=None),
    applies_linux_only_waivers=False,
    promoting_sample="#include <math.h>\nfloat f(float x) { return sqrt(x); }",
    other_host_sample="#if defined(__linux__)\nint only_linux();\n#endif\n",
)


def provisioned_target_flags(root: Path, target: str) -> tuple[str, ...]:
    """The target's provisioned sysroot and GCC, whose conda triple clang-tidy's wheel does not search for."""
    triple = conda_triple(target)
    return (f"--sysroot={root.as_posix()}/{triple}/sysroot",
            f"--gcc-install-dir={root.as_posix()}/lib/gcc/{triple}/{PROVISIONED_GCC_VERSION}")


def provisioned(root: Path) -> LintHost:
    """Lint on a Linux host, which reads against what `provision` built at `root`."""
    return LintHost(
        targets=LINUX_TARGETS,
        target_flags={target: provisioned_target_flags(root, target) for target in LINUX_TARGETS},
        window_sources=WindowSources(sdl=SDL_SOURCE, imgui=IMGUI_SOURCE, provisioned_at=root),
        applies_linux_only_waivers=True,
        # libstdc++'s <math.h> gives the float overload, so that only the global function promotes.
        promoting_sample="#include <cmath>\nfloat f(float x) { return static_cast<float>(::sqrt(x)); }",
        other_host_sample="#if defined(_WIN32)\nint only_windows();\n#endif\n",
    )
