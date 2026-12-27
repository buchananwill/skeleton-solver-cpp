"""The session of a preset, and where its stages run: on Windows, in WSL, or on a Linux host itself (foundation
decisions 28 to 30, 40 to 44; verification decisions 7 to 11; Linux workspace decisions 9 and 19).

From Windows, Linux presets run in WSL, by `wsl.exe` at its fixed path, in `ENVIRONMENT` and what a stage adds; on a
Linux host they run directly, in the bare environment and what a stage adds.
"""

from __future__ import annotations

import os
import subprocess
from collections.abc import Mapping, Sequence
from pathlib import Path
from typing import NamedTuple

import hosts
import programs
import toolchains
from programs import Refusal
from toolchain_layout import ENVIRONMENT
from toolchains import Toolchain

DISTRIBUTION = "Ubuntu"
LINUX_VARIABLES = tuple(f"{name}={value}" for name, value in ENVIRONMENT.items())  # as WSL's `env` takes them
STAGE_SECONDS = 1800  # a stage's limit: in WSL, the inner `timeout`'s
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


def is_sanitised(session: Session) -> bool:
    return session.preset in hosts.SANITISED_PRESETS


def pinned_llvm_root(session: Session) -> str:
    """The pinned LLVM of the session's host, as CMake and clang spell a path."""
    return hosts.LINUX_SIDE.root if is_linux(session) else hosts.host_api.WINDOWS_LLVM.as_posix()


def pinned_llvm_tool(session: Session, name: str) -> str:
    return hosts.LINUX_SIDE.tool(name) if is_linux(session) else hosts.host_api.windows_llvm_tool(name).as_posix()


def window_variables() -> dict[str, str]:
    """What a program that opens a window takes from the caller's environment, which is otherwise never read."""
    return {name: os.environ[name] for name in hosts.ROSTER.window_variables if name in os.environ}


def last_lines(*streams: bytes) -> list[str]:
    """What is shown of a failed stage's streams, taken one after another: the end."""
    lines = "".join(programs.text_of(stream) for stream in streams).splitlines()
    return lines[-SHOWN_LINES:]


def tail_of(done: Done) -> list[str]:
    return last_lines(done.stdout, done.stderr)


def run_stage(command: Sequence[str | Path] | str, environment: Mapping[str, str], seconds: float, *,
              cwd: Path | None = None) -> Done:
    """A timeout fails the stage as verification decision 11 says. It runs at the repository unless told otherwise."""
    try:
        return programs.run(command, environment, cwd=cwd or toolchains.REPOSITORY, seconds=seconds)
    except programs.Timeout as timeout:
        raise BuildFailure([str(timeout)]) from timeout


def run_wsl(words: Sequence[str], variables: Mapping[str, str], distribution: str = DISTRIBUTION) -> Done:
    api = hosts.host_api
    programs.require_tool(api.WSL, [api.WINDOWS])
    inside = ["env", "-i", *LINUX_VARIABLES, *(f"{name}={value}" for name, value in variables.items()), *words]
    command = [api.WSL, "-d", distribution, "--cd", api.linux_path(toolchains.REPOSITORY), "--exec", "timeout",
               str(STAGE_SECONDS), *inside]
    done = run_stage(command, programs.bare_environment(), STAGE_SECONDS + BACKSTOP_SECONDS)
    require_ran_in_wsl(" ".join(words), done)
    return done


def linux_tool_roots() -> list[str]:
    """Where a tool of a Linux preset may lie, as its programs spell a path: the host's roots, and the repository that
    built it."""
    return [*hosts.LINUX_SIDE.tool_roots, hosts.host_api.linux_path(toolchains.REPOSITORY)]


def host_tool(word: str) -> str:
    """A program by its absolute path: a bare name is what the host's `/usr` gives, and a path has to lie inside the
    tool roots."""
    if not os.path.isabs(word):
        usr = hosts.host_api.USR_ROOT
        return str(programs.require_tool(usr / "bin" / word, [usr]))
    return str(programs.require_tool(Path(word), map(Path, linux_tool_roots())))


def run_here(words: Sequence[str], variables: Mapping[str, str]) -> Done:
    return run_stage([host_tool(words[0]), *words[1:]], programs.bare_environment() | dict(variables), STAGE_SECONDS)


def run_linux(words: Sequence[str | Path], variables: Mapping[str, str] | None = None) -> Done:
    """A program of a Linux preset: through `wsl.exe` from Windows, which also bounds it from inside, and here
    otherwise. With no variables it is a `toolchains.Run` for the Linux host."""
    spelt, given = [str(word) for word in words], variables or {}
    return run_wsl(spelt, given) if hosts.IS_WINDOWS else run_here(spelt, given)


def wsl_message(done: Done) -> str:
    # wsl.exe writes its own messages in UTF-16.
    return " ".join(tail_of(done)).replace("\0", "")


def require_ran_in_wsl(what: str, done: Done) -> None:
    """A stage the inner `timeout` stopped fails; what `timeout`, `env` or `wsl.exe` could not run is refused."""
    if done.returncode == TIMEOUT_EXIT:
        raise BuildFailure([programs.stopped_line(STAGE_SECONDS, what), *tail_of(done)])
    if done.returncode in UNRUN_EXITS or done.returncode > LAST_LINUX_EXIT:
        raise Refusal(f"WSL could not run {what}, exit code {done.returncode}: {wsl_message(done)}")
