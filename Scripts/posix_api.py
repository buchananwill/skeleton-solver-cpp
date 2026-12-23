"""The POSIX twin of `windows_api` (Linux workspace decision 3): the session that holds a program's tree, the account's
home directory and a process's start time, under that module's names."""

from __future__ import annotations

import contextlib
import os
import pwd
import signal
import subprocess
from collections.abc import Iterator
from pathlib import Path

START_OPTIONS = {"start_new_session": True}  # a session of its own makes the program the leader of its tree
ZOMBIE_STATES = ("Z", "X")  # what `/proc/<pid>/stat` says of a process that has ended and is not yet reaped
STATE_FIELD = 0  # among the fields after the command name, which may hold anything: field 3 of the record
START_FIELD = 19  # and field 22


class Job:
    """The tree one program leads; the program's process id names its process group."""

    leader: int | None = None


def short_name(path: Path) -> str:
    """POSIX has no second name of a component."""
    return path.name


@contextlib.contextmanager
def job_object(kill_on_close: bool) -> Iterator[Job]:
    """A holder of a tree, left on leaving. Leaving stops nothing, unless `kill_on_close`: then it stops what the tree
    still runs. A process that is killed takes nothing with it here, as no kernel object outlives it."""
    job = Job()
    try:
        yield job
    finally:
        if kill_on_close:
            stop_job(job)


def start_in_job(job: Job, process: subprocess.Popen[bytes]) -> None:
    """Hold a program that `START_OPTIONS` started as a session's leader."""
    job.leader = process.pid


def stop_job(job: Job) -> None:
    """Stop every program of the tree. A tree already gone is what stopping it asks for."""
    if job.leader is not None:
        with contextlib.suppress(ProcessLookupError):
            os.killpg(job.leader, signal.SIGKILL)


def profile_directory() -> Path:
    """The account's home directory, which the password database gives: no variable moves it."""
    return Path(pwd.getpwuid(os.getuid()).pw_dir)


def creation_time(process: int) -> int | None:
    """When the process started, in clock ticks since boot, or None where that process id is not running."""
    try:
        record = Path(f"/proc/{process}/stat").read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    fields = record.rpartition(")")[2].split()
    return None if fields[STATE_FIELD] in ZOMBIE_STATES else int(fields[START_FIELD])
