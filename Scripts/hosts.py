"""Which host this is, and what differs by host (Linux workspace decisions 1, 15, 17 and 18).

The one module that asks. It reads no other module of the tooling, so that every one of them can read it.
"""

from __future__ import annotations

import sys

IS_WINDOWS = sys.platform == "win32"

WORKSPACE_PRESETS = ("linux_gcc", "linux_gcc_fma", "linux_gcc_exceptions_rtti", "linux_clang", "linux_clang_fma",
                     "linux_clang_sanitised")
VIEWER_PRESET = "windows_viewer" if IS_WINDOWS else "linux_viewer"  # in neither `builds.PRESETS` nor its closing presets
CLOSING_PRESETS = (("windows_clang_sanitised", "windows_msvc", "linux_gcc_fma") if IS_WINDOWS
                   else ("linux_clang_sanitised", "linux_gcc", "linux_gcc_fma"))
REFERENCE_PRESET = "windows_msvc" if IS_WINDOWS else "linux_gcc"  # whose pictures the others must equal
PRESET_COUNT = "fifteen" if IS_WINDOWS else "six"  # of `builds.PRESETS`, those this host runs
