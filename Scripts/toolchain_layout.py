"""What the toolchain is: its pins, where each thing lies in the one `provision` builds, and what a Linux host gives
(Linux workspace decisions 6, 8, 9, 12 and 19). It reads no other module, so that both twins and `hosts` can read it.
"""

from __future__ import annotations

from pathlib import Path

LLVM_VERSION = "22.1.8"
PROVISIONED_CLANG_VERSION = "22.1.5"  # conda-forge has no clang 22.1.8 (Linux workspace decision 12)
PROVISIONED_GCC_VERSION = "15.2.0"
ACCOUNT_FOLDER = Path(".local") / "share" / "skeleton-solver"  # under the account's home
TOOLCHAIN_FOLDER = ACCOUNT_FOLDER / "toolchain"
ORACLE_RUNTIME_FOLDER = ACCOUNT_FOLDER / "oracle-runtime"  # the oracle's Node and TypeScript, beside the toolchain
TOOLCHAIN_VARIABLE = "SKELETON_SOLVER_TOOLCHAIN"  # the provisioned root, where `linux_viewer` finds SDL, ImGui and X11
WHEELS = Path("wheels")
SOURCES = Path("sources")
SDL_SOURCE = SOURCES / "SDL3"  # named for what FetchContent calls each, and read by `linux_viewer`
IMGUI_SOURCE = SOURCES / "IMGUI"
CLANG_FORMAT = WHEELS / "clang_format" / "data" / "bin" / "clang-format"
CLANG_TIDY = WHEELS / "clang_tidy" / "data" / "bin" / "clang-tidy"
X64_TARGET = "x86_64-linux-gnu"
LINUX_TARGETS = (X64_TARGET, "aarch64-linux-gnu")
USR = "/usr"  # what a Linux host gives: CMake, Ninja, QEMU, Python and Git (decision 9)
SEARCH_PATH = "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin"
ENVIRONMENT = {"PATH": SEARCH_PATH, "LANG": "C.UTF-8", "TMPDIR": "/tmp"}  # what a Linux preset's stage starts in


def conda_triple(target: str) -> str:
    """What conda-forge's packages call a Linux target: the provisioned compilers, folders and sysroots go by it."""
    return target.replace("-linux-gnu", "-conda-linux-gnu")
