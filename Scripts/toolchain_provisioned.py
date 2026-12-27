"""The toolchain on a Linux host: what `provision` built, refused unless its stamp matches the lock, held for the
process and with each tool held to its own pin (Linux workspace decisions 8, 10, 11, 12 and 22). `host_toolchain`
reaches it where `hosts` names it, and `provision` writes what this reads. The oracle's runtime is stamped and held
by the same functions (`oracle_runtime`).
"""

from __future__ import annotations

import atexit
import functools
import hashlib
import subprocess
from pathlib import Path
from typing import BinaryIO

import hosts
import pin_checks
import programs
import sessions
import toolchains
from programs import Refusal
from toolchain_layout import CLANG_FORMAT, CLANG_TIDY, LLVM_VERSION, PROVISIONED_GCC_VERSION
from toolchains import Toolchain

LOCK = Path(__file__).resolve().with_name("linux_toolchain.lock")
STAMP_NAME = ".provisioned"  # holds the lock's digest, and is written last
LOCK_SUFFIX = ".lock"
GCC_QUESTION = "-dumpfullversion"  # GCC's own: its `--version` carries conda-forge's build


def file_digest(path: Path) -> str:
    """The SHA-256 of a file's bytes, as a lock writes it."""
    return hashlib.sha256(path.read_bytes()).hexdigest()


def lock_digest(lock: Path) -> str:
    try:
        return file_digest(lock)
    except OSError as error:
        raise Refusal(f"{lock.name} cannot be read: {error}") from error


def is_current(root: Path, lock: Path) -> bool:
    stamp = root / STAMP_NAME
    return stamp.is_file() and stamp.read_text(encoding="utf-8").strip() == lock_digest(lock)


def require_current(root: Path, lock: Path = LOCK) -> None:
    """Every other operation's first step: no operation provisions as a side effect (decision 11)."""
    if not is_current(root, lock):
        raise Refusal(f"nothing provisioned at {root} matches {lock.name}: run python Scripts/dev.py provision")


def lock_file(root: Path) -> Path:
    """The account's lock on what `provision` built at `root`, which every worktree shares."""
    return root.with_name(root.name + LOCK_SUFFIX)


@functools.cache
def held_for_use(root: Path) -> BinaryIO:
    """What stands at `root` kept from being replaced while this process lives: the operating system frees the lock
    with it."""
    handle = lock_file(root).open("a+b")
    try:
        hosts.host_api.share_lock(handle)
    except OSError as error:
        handle.close()
        raise Refusal(f"provision is replacing what stands at {root}: {error}") from error
    atexit.register(handle.close)
    return handle


def use_current(root: Path, lock: Path = LOCK) -> None:
    """Hold what `provision` built at `root` for this process, and refuse it unless it matches the lock, before and
    after the hold: a provision can have replaced it in between."""
    require_current(root, lock)
    held_for_use(root)
    require_current(root, lock)


def dumped_version(done: subprocess.CompletedProcess[bytes]) -> str:
    return programs.text_of(done.stdout).strip() or "none"


def resolve() -> Toolchain:
    side = hosts.LINUX_SIDE
    root = hosts.PROVISIONED_ROOT
    use_current(root)
    environment = programs.bare_environment()
    roots = tuple(map(Path, sessions.linux_tool_roots()))
    tools = [(Path(side.tool("clang++")), side.clang_version), (root / CLANG_FORMAT, LLVM_VERSION),
             (root / CLANG_TIDY, LLVM_VERSION)]
    clang, clang_format, clang_tidy = toolchains.held_to_their_pins(tools, environment, roots)
    gcc = programs.require_tool(Path(side.gcc_tool("g++")), roots)
    toolchains.require_version(gcc, toolchains.run_in(environment), PROVISIONED_GCC_VERSION, GCC_QUESTION,
                               dumped_version)
    pin_checks.require_linux_clang()
    return Toolchain(
        environment=environment, installation=None, roots=roots, clang=clang, clang_format=clang_format,
        clang_tidy=clang_tidy,
        description=(f"clang {side.clang_version}, clang-format and clang-tidy {LLVM_VERSION}, "
                     f"GCC {PROVISIONED_GCC_VERSION} (provisioned at {root})"))
