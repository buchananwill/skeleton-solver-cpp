"""Where the gate's own stages work, and what they share: the snapshot, a plant's edit and restore, and the programs a
stage runs for a toolchain (foundation decisions 25 and 26).

Each stage is a goal of `builds.perform`: it takes a session, returns its figure and raises `BuildFailure` or `Refusal`.
A session's preset names the toolchain the stage runs on, which is also what says whether it runs in WSL.
"""

from __future__ import annotations

import contextlib
import os
import shlex
import shutil
import stat
from collections.abc import Callable, Iterator, Sequence
from pathlib import Path
from typing import NamedTuple

import builds
import hosts
import programs
import sessions
import toolchains
from hosts import host_api
from sessions import BuildFailure, Done, Session

GATE = toolchains.REPOSITORY / "build" / "gate"  # the one directory the gate deletes
SNAPSHOT = GATE / "tree"
WORK = GATE / "work"  # copies and objects the gate's own stages make
# The six toolchains, each by the preset that uses it.
TOOLCHAIN_PRESETS = ("windows_msvc", "windows_clang", "linux_gcc", "linux_clang", "linux_arm64_gcc",
                     "linux_arm64_clang")
TextEdit = Callable[[str], str | None]  # a file's new text, or None to delete it


class Compiler(NamedTuple):
    path: str  # as the session's host reads it
    host_flags: tuple[str, ...]  # an optimised build with FMA available, which ARM64 always has
    target_flags: tuple[str, ...] = ()
    cmake_definitions: tuple[str, ...] = ()  # what CMake is told to cross-compile


def compiler_of(session: Session) -> Compiler:
    if sessions.is_msvc(session):
        cl = Path(session.toolchain.environment["VCToolsInstallDir"]) / "bin" / "Hostx64" / "x64" / "cl.exe"
        return Compiler(str(cl), host_flags=("/O2", "/arch:AVX2"))
    if sessions.is_clang(session):
        path = hosts.LINUX_SIDE.tool("clang++") if sessions.is_linux(session) else str(session.toolchain.clang)
    else:
        path = "/usr/bin/aarch64-linux-gnu-g++" if sessions.is_arm64(session) else "/usr/bin/g++"
    if not sessions.is_arm64(session):
        return Compiler(path, host_flags=("-O2", "-march=x86-64-v3"))
    target = ("--target=aarch64-linux-gnu",) if sessions.is_clang(session) else ()
    system = ("-DCMAKE_SYSTEM_NAME=Linux", "-DCMAKE_SYSTEM_PROCESSOR=aarch64")
    cmake_target = ("-DCMAKE_CXX_COMPILER_TARGET=aarch64-linux-gnu",) if target else ()
    return Compiler(path, host_flags=("-O2",), target_flags=target, cmake_definitions=(*system, *cmake_target))


def on(session: Session, preset: str) -> Session:
    """The same run on another toolchain."""
    return session._replace(preset=preset)


def spelt(session: Session, path: Path) -> str:
    """The path as the session's host reads it."""
    return host_api.linux_path(path) if sessions.is_linux(session) else str(path)


def require(holds: bool, *lines: str) -> None:
    if not holds:
        raise BuildFailure(list(lines))


def raise_problems(problems: Sequence[str]) -> None:
    if problems:
        raise BuildFailure(list(problems))


def require_fails(what: str, done: Done, saying: str = "") -> None:
    """A plant must fail, and with its detector's own words where they are given."""
    require(done.returncode != 0 and saying in programs.output_of(done), f"undetected: {what}",
            *sessions.tail_of(done))


def require_built(what: str, done: Done) -> None:
    require(done.returncode == 0, f"{what} did not build", *sessions.tail_of(done))


def remove_tree(directory: Path) -> None:
    """Delete the directory, git's read-only objects included."""
    if not directory.exists():
        return
    for folder, _, files in os.walk(directory):
        for name in files:
            os.chmod(Path(folder) / name, stat.S_IWRITE)
    shutil.rmtree(directory)


def first_replaced(old: str, new: str) -> TextEdit:
    def edit(text: str) -> str:
        return text.replace(old, new, 1)

    return edit


def deleted(_text: str) -> None:
    return None


@contextlib.contextmanager
def planted(paths: Sequence[Path], edit: TextEdit) -> Iterator[None]:
    """Each file edited for the block and restored after it. An edit that changes nothing is a plant that was never
    made, which would prove nothing, so it is a failure."""
    originals = {path: path.read_bytes() for path in paths}
    try:
        for path, original in originals.items():
            changed = edit(original.decode())
            if changed is None:
                path.unlink()
                continue
            require(changed.encode() != original, f"the plant changes nothing in {path.name}")
            path.write_bytes(changed.encode())
        yield
    finally:
        # Written afresh, so that the next build sees a newer file than the planted one it compiled.
        for path, original in originals.items():
            path.write_bytes(original)


def run_words(session: Session, words: Sequence[str], *, isolated: bool = False) -> Done:
    """A program on the session's host, in the built environment on Windows. `isolated` gives it no network, which only
    WSL can."""
    if sessions.is_linux(session):
        inside = ["unshare", "-rn", *words] if isolated else list(words)
        return sessions.run_linux(inside, builds.cmake_variables(session))
    return sessions.run_stage(words, session.toolchain.environment, sessions.STAGE_SECONDS)


def build_directory(tree: Path, preset: str) -> Path:
    return tree / "build" / preset


def build_target(session: Session, target: str) -> Done:
    """One target of the snapshot's build of the session's preset."""
    directory = build_directory(SNAPSHOT, session.preset)
    return builds.run_cmake(session, "--build", spelt(session, directory), "--target", target)


def cmake_build(session: Session, source: Path, directory: Path, definitions: Sequence[str], what: str, *,
                target: str | None = None, isolated: bool = False) -> None:
    """Configure a build of the gate's own and build it. `isolated` gives a Linux build no network."""
    configure = ["-S", spelt(session, source), "-B", spelt(session, directory), "-G", "Ninja", *definitions]
    build = ["--build", spelt(session, directory), *(["--target", target] if target else [])]
    for step in (configure, build):
        done = (run_words(session, ["cmake", *step], isolated=True) if isolated and sessions.is_linux(session)
                else builds.run_cmake(session, *step))
        require(done.returncode == 0, f"{session.preset}: {what} failed", *sessions.tail_of(done))


def compile_entry(session: Session, entry: dict[str, str], *, source: Path | None = None,
                  extra: Sequence[str] = ()) -> Done:
    """One entry of a compile database run again, its source replaced and flags added, so that a plant is compiled with
    exactly the preset's flags."""
    old = entry["file"]
    new = old if source is None else spelt(session, source)
    directory = entry["directory"]
    if sessions.is_linux(session):
        words = shlex.split(entry["command"])
        require(old in words, f"the compile command does not name {old}")
        at = words.index(old)
        words[at:at + 1] = [*extra, new]
        # `env -C` runs the command in the entry's directory, against which its relative paths are written.
        return run_words(session, ["env", "-C", directory, *words])
    command = entry["command"]
    native = old.replace("/", "\\")
    named = native if native in command else old
    require(named in command, f"the compile command does not name {old}")
    command = command.replace(f"-c {named}", " ".join([*extra, "-c", new]))
    return programs.run(command, session.toolchain.environment, cwd=Path(directory), seconds=sessions.STAGE_SECONDS)
