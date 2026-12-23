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

import builds
import programs
import sessions
import toolchains
from sessions import BuildFailure, Done, Session

GATE = toolchains.REPOSITORY / "build" / "gate"  # the one directory the gate deletes
TREE = GATE / "tree"  # the snapshot
WORK = GATE / "work"  # copies and objects the gate's own stages make
# The six toolchains, each by the preset that uses it.
TOOLCHAIN_PRESETS = ("windows_msvc", "windows_clang", "linux_gcc", "linux_clang", "linux_arm64_gcc",
                     "linux_arm64_clang")
Edit = Callable[[str], str]


def on(session: Session, preset: str) -> Session:
    """The same run on another toolchain."""
    return session._replace(preset=preset)


def spelt(session: Session, path: Path) -> str:
    """The path as the session's host reads it."""
    return sessions.wsl_path(path) if sessions.is_linux(session) else str(path)


def require(holds: bool, *lines: str) -> None:
    if not holds:
        raise BuildFailure(list(lines))


def raise_problems(problems: Sequence[str]) -> None:
    if problems:
        raise BuildFailure(list(problems))


def remove_tree(directory: Path) -> None:
    """Delete the directory, git's read-only objects included."""
    if not directory.exists():
        return
    for folder, _, files in os.walk(directory):
        for name in files:
            os.chmod(Path(folder) / name, stat.S_IWRITE)
    shutil.rmtree(directory)


def replaced(old: str, new: str) -> Edit:
    def edit(text: str) -> str:
        return text.replace(old, new, 1)

    return edit


@contextlib.contextmanager
def planted(paths: Sequence[Path], edit: Edit) -> Iterator[None]:
    """Each file edited for the block and restored after it. An edit that changes nothing is a plant that was never
    made, which would prove nothing, so it is a failure."""
    originals = {path: path.read_bytes() for path in paths}
    try:
        for path, original in originals.items():
            changed = edit(original.decode()).encode()
            require(changed != original, f"the plant changes nothing in {path.name}")
            path.write_bytes(changed)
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
        return sessions.run_wsl(inside, builds.cmake_variables(session))
    return sessions.run_stage(words, session.toolchain.environment, sessions.STAGE_SECONDS)


def output_of(done: Done) -> str:
    return programs.text_of(done.stdout) + programs.text_of(done.stderr)


def build_directory(tree: Path, preset: str) -> Path:
    return tree / "build" / preset


def build_target(session: Session, tree: Path, target: str) -> Done:
    return builds.run_cmake(session, "--build", spelt(session, build_directory(tree, session.preset)), "--target",
                            target)


def built(session: Session, directory: Path, target: str) -> Path:
    name = target if sessions.is_linux(session) else f"{target}.exe"
    found = [path for path in directory.rglob(name) if path.is_file()]
    require(len(found) == 1, f"expected one {name} under {directory}, found {len(found)}")
    return found[0]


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
