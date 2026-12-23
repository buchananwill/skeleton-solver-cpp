"""What the toolchain is: its pins, and where each thing lies in the one `provision` builds (Linux workspace decisions 6,
8 and 12). It reads no other module, so that every host's records can read it.
"""

from __future__ import annotations

from pathlib import Path

LLVM_VERSION = "22.1.8"
PROVISIONED_CLANG_VERSION = "22.1.5"  # conda-forge has no clang 22.1.8 (Linux workspace decision 12)
PROVISIONED_GCC_VERSION = "15.2.0"
ACCOUNT_FOLDER = Path(".local") / "share" / "skeleton-solver"  # under the account's home
TOOLCHAIN_FOLDER = ACCOUNT_FOLDER / "toolchain"
LINT_LOCK_FOLDER = ACCOUNT_FOLDER / "lint"
STAMP_NAME = ".provisioned"  # holds the lock's digest, and is written last
ASIDE_SUFFIX = ".previous"
LOCK_SUFFIX = ".lock"
WORK_PREFIX = "toolchain.new-"
WHEELS = Path("wheels")
SOURCES = Path("sources")
SDL_SOURCE = SOURCES / "SDL3"  # named for what FetchContent calls each, and read by `linux_viewer`
IMGUI_SOURCE = SOURCES / "IMGUI"
CLANG_FORMAT = WHEELS / "clang_format" / "data" / "bin" / "clang-format"
CLANG_TIDY = WHEELS / "clang_tidy" / "data" / "bin" / "clang-tidy"
X64_TARGET = "x86_64-linux-gnu"
ARM64_TARGET = "aarch64-linux-gnu"
LINUX_TARGETS = (X64_TARGET, ARM64_TARGET)


def conda_triple(target: str) -> str:
    """What conda-forge's packages call a Linux target: the provisioned compilers, folders and sysroots go by it."""
    return target.replace("-linux-gnu", "-conda-linux-gnu")
