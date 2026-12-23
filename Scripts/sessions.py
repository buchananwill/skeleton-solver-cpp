"""The session of a preset, and where its stages run: on Windows, in WSL, or on a Linux host itself (foundation
decisions 28 to 30, 40 to 44; verification decisions 7 to 11; Linux workspace decisions 9 and 19).

From Windows, Linux presets run in WSL, by `wsl.exe` at its fixed path, in an environment of three variables and what a
stage adds. On a Linux host they run directly, in the bare environment and what a stage adds.
"""

from __future__ import annotations

import os
import subprocess
from collections.abc import Mapping, Sequence
from pathlib import Path
from typing import NamedTuple

import programs
import provision
import toolchains
from hosts import IS_WINDOWS
from programs import LINUX_LANGUAGE, LINUX_SEARCH_PATH, LINUX_TEMPORARY, SYSTEM32, WINDOWS, Refusal
from toolchains import Toolchain

WSL = SYSTEM32 / "wsl.exe"
DISTRIBUTION = "Ubuntu"
LINUX_VARIABLES = (f"PATH={LINUX_SEARCH_PATH}", f"LANG={LINUX_LANGUAGE}", f"TMPDIR={LINUX_TEMPORARY}")
HOST_TOOLS = provision.HOST_ROOT / "bin"  # where a Linux host's CMake, CTest and the like are
WINDOW_VARIABLES = ("DISPLAY", "XAUTHORITY", "XDG_RUNTIME_DIR")  # what a window needs on this host (decision 19)
STAGE_SECONDS = 1800  # in WSL, the inner `timeout`'s limit
BACKSTOP_SECONDS = 60  # what the outer timer allows beyond it, so that the inner one fires first
TIMEOUT_EXIT = 124  # `timeout` stopped what it ran
UNRUN_EXITS = (125, 126, 127)  # `timeout` or `env` could not run what they were given
LAST_LINUX_EXIT = 255  # a code beyond it is `wsl.exe`'s own failure
SHOWN_LINES = 200  # of a failed stage's output, from its end
Done = subprocess.CompletedProcess[bytes]


class BuildFailure(Exception):
    """A stage that ran and failed: the operation that meets it is FAIL, and the lines say how."""

    def __init__(self, lines: Sequence[str]):
        super().__init__("\n".join(lines))
        self.lines = tuple(lines)


class Session(NamedTuple):
    """A preset, the toolchain it runs in and, for a test, the filter."""

    preset: str
    toolchain: Toolchain
    test_filter: str | None = None


def is_linux(session: Session) -> bool:
    return session.preset.startswith("linux_")


def is_clang(session: Session) -> bool:
    return "clang" in session.preset.split("_")


def is_msvc(session: Session) -> bool:
    return "msvc" in session.preset.split("_")


def is_arm64(session: Session) -> bool:
    return "arm64" in session.preset.split("_")


def pinned_llvm_root(session: Session) -> str:
    """The pinned LLVM of the session's host, as CMake and clang spell a path."""
    return toolchains.LINUX_LLVM if is_linux(session) else toolchains.WINDOWS_LLVM.as_posix()


def pinned_llvm_tool(session: Session, name: str) -> str:
    suffix = "" if is_linux(session) else ".exe"
    return f"{pinned_llvm_root(session)}/bin/{name}{suffix}"


def wsl_path(path: Path) -> str:
    return f"/mnt/{path.drive[0].lower()}/" + "/".join(path.parts[1:])


def linux_path(path: Path) -> str:
    """The path as a Linux preset's programs read it."""
    return wsl_path(path) if IS_WINDOWS else path.as_posix()


def window_variables() -> dict[str, str]:
    """What a program that opens a window takes from the caller's environment, which is otherwise never read."""
    return {} if IS_WINDOWS else {name: os.environ[name] for name in WINDOW_VARIABLES if name in os.environ}


def last_lines(*streams: bytes) -> list[str]:
    """What is shown of a failed stage's streams, taken one after another: the end."""
    lines = "".join(programs.text_of(stream) for stream in streams).splitlines()
    return lines[-SHOWN_LINES:]


def tail_of(done: Done) -> list[str]:
    return last_lines(done.stdout, done.stderr)


def run_stage(command: Sequence[str | Path], environment: Mapping[str, str], seconds: float) -> Done:
    """A timeout fails the stage as verification decision 11 says."""
    try:
        return programs.run(command, environment, cwd=toolchains.REPOSITORY, seconds=seconds)
    except programs.Timeout as timeout:
        raise BuildFailure([str(timeout)]) from timeout


def run_wsl(words: Sequence[str], variables: Mapping[str, str], distribution: str = DISTRIBUTION) -> Done:
    programs.require_tool(WSL, [WINDOWS])
    inside = ["env", "-i", *LINUX_VARIABLES, *(f"{name}={value}" for name, value in variables.items()), *words]
    command = [WSL, "-d", distribution, "--cd", wsl_path(toolchains.REPOSITORY), "--exec", "timeout",
               str(STAGE_SECONDS), *inside]
    done = run_stage(command, programs.bare_environment(), STAGE_SECONDS + BACKSTOP_SECONDS)
    require_ran_in_wsl(" ".join(words), done)
    return done


def host_tool(word: str) -> str:
    """A program this host's `/usr` gives, by its absolute path."""
    return word if os.path.isabs(word) else str(programs.require_tool(HOST_TOOLS / word, [provision.HOST_ROOT]))


def run_linux(words: Sequence[str], variables: Mapping[str, str]) -> Done:
    """A program of a Linux preset: in WSL from Windows, and otherwise here, in the bare environment and `variables`."""
    if IS_WINDOWS:
        return run_wsl(words, variables)
    command = [host_tool(words[0]), *words[1:]]
    environment = programs.bare_environment() | {"PATH": toolchains.LINUX_STAGE_PATH} | dict(variables)
    return run_stage(command, environment, STAGE_SECONDS)


def run_in_linux(command: Sequence[str | Path]) -> Done:
    """A program of a Linux preset, with nothing added to its environment: a `toolchains.Run` for the Linux host."""
    return run_linux([str(word) for word in command], {})


def wsl_message(done: Done) -> str:
    # wsl.exe writes its own messages in UTF-16.
    return " ".join(tail_of(done)).replace("\0", "")


def require_ran_in_wsl(what: str, done: Done) -> None:
    """A stage the inner `timeout` stopped fails; what `timeout`, `env` or `wsl.exe` could not run is refused."""
    if done.returncode == TIMEOUT_EXIT:
        raise BuildFailure([programs.stopped_line(STAGE_SECONDS, what), *tail_of(done)])
    if done.returncode in UNRUN_EXITS or done.returncode > LAST_LINUX_EXIT:
        raise Refusal(f"WSL could not run {what}, exit code {done.returncode}: {wsl_message(done)}")
