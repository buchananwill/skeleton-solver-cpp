"""Where a preset's stage runs: the session that names it, and the programs that run for it on Windows or in WSL
(foundation decisions 28 to 30, 40 to 44; verification decisions 7 to 11).

Linux presets run in WSL, by `wsl.exe` at its fixed path, in an environment of three variables and what a stage adds.
"""

from __future__ import annotations

import os
import posixpath
import subprocess
from collections.abc import Mapping, Sequence
from pathlib import Path
from typing import NamedTuple

import programs
import toolchains
from programs import SYSTEM32, WINDOWS, Refusal
from toolchains import REPOSITORY, Toolchain

WSL = SYSTEM32 / "wsl.exe"
DISTRIBUTION = "Ubuntu"
LINUX_VARIABLES = ("PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin", "LANG=C.UTF-8", "TMPDIR=/tmp")
LINUX_ROOT = "/usr"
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


def wsl_path(path: Path) -> str:
    return f"/mnt/{path.drive[0].lower()}/" + "/".join(path.parts[1:])


def tail_of(done: Done) -> list[str]:
    lines = (programs.text_of(done.stdout) + programs.text_of(done.stderr)).splitlines()
    return lines[-SHOWN_LINES:]


def run_stage(command: Sequence[str | Path], environment: Mapping[str, str], seconds: float) -> Done:
    """A timeout fails the stage as verification decision 11 says."""
    try:
        return programs.run(command, environment, cwd=REPOSITORY, seconds=seconds)
    except programs.Timeout as timeout:
        raise BuildFailure([str(timeout)]) from timeout


def run_wsl(words: Sequence[str], variables: Mapping[str, str]) -> Done:
    programs.require_tool(WSL, [WINDOWS])
    inside = ["env", "-i", *LINUX_VARIABLES, *(f"{name}={value}" for name, value in variables.items()), *words]
    command = [WSL, "-d", DISTRIBUTION, "--cd", wsl_path(REPOSITORY), "--exec", "timeout", str(STAGE_SECONDS), *inside]
    done = run_stage(command, programs.bare_environment(), STAGE_SECONDS + BACKSTOP_SECONDS)
    require_ran_in_wsl(" ".join(words), done)
    return done


def wsl_message(done: Done) -> str:
    # wsl.exe writes its own messages in UTF-16.
    return " ".join(tail_of(done)).replace("\0", "")


def require_ran_in_wsl(what: str, done: Done) -> None:
    """A stage the inner `timeout` stopped fails; what `timeout`, `env` or `wsl.exe` could not run is refused."""
    if done.returncode == TIMEOUT_EXIT:
        raise BuildFailure([programs.stopped_line(STAGE_SECONDS, what), *tail_of(done)])
    if done.returncode in UNRUN_EXITS or done.returncode > LAST_LINUX_EXIT:
        raise Refusal(f"WSL could not run {what}, exit code {done.returncode}: {wsl_message(done)}")


def is_inside_linux(value: str, roots: Sequence[str]) -> bool:
    normal = posixpath.normpath(value)
    return posixpath.isabs(value) and any(normal == root or normal.startswith(f"{root}/") for root in roots)


def require_inside_linux(shown: str, value: str, roots: Sequence[str]) -> None:
    """The WSL twin of `programs.require_inside`, on the text alone; `shown` is what the refusal names."""
    if not is_inside_linux(value, roots):
        raise Refusal(f"outside the allowed roots, not opened: {shown}")


def resolved_in_wsl(values: Sequence[str]) -> list[str]:
    """The values with their links followed, by `realpath` (which opens nothing); run on values already inside."""
    done = run_wsl(["realpath", "-m", "--", *values], {})
    resolved = programs.text_of(done.stdout).splitlines()
    if done.returncode != 0 or len(resolved) != len(values):
        raise Refusal("WSL could not resolve the cached tool paths")
    return resolved


def resolved_paths(session: Session, values: Sequence[str]) -> list[str]:
    """The values with their links followed, to be compared: by `realpath` in WSL, and in Windows by its own, in the
    one spelling that paths are compared in as text."""
    if not values:
        return []
    if is_linux(session):
        return resolved_in_wsl(values)
    return [toolchains.spelling(os.path.realpath(value)) for value in values]
