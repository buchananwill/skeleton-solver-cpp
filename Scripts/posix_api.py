"""The POSIX twin of `windows_api` (Linux workspace decision 3): where this host keeps what the tooling runs, the session
that holds a program's tree, the per-account lock, the account's home directory and a process's start time, under that
module's names.

A session's id is its leader's process id, which the kernel does not give out again while any process of the session
lives, a zombie included. So a tree is stopped by walking its session, each member by a process descriptor, and never by
`killpg`: that signals one process group, which Ninja's jobs leave, and names by a number nothing holds once the leader
is reaped. `posix_api` run as a program is the watcher that stands for a job object's closing when this process is killed.
"""

from __future__ import annotations

import atexit
import contextlib
import errno
import fcntl
import os
import pwd
import signal
import subprocess
import sys
import threading
import time
from collections.abc import Iterator
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path
from typing import BinaryIO, NamedTuple

from linux_side import ENVIRONMENT, USR
from toolchain_layout import LINT_LOCK_FOLDER

GIT_ROOT = Path(USR)
GIT = GIT_ROOT / "bin" / "git"
NODE_ROOT = Path(USR) / "local"  # where this host installs Node
NODE = NODE_ROOT / "bin" / "node"
LOCK_FOLDER = LINT_LOCK_FOLDER  # under the account's home, beside the toolchain
LOCK_HELD_ERRORS = (errno.EWOULDBLOCK, errno.EACCES)  # what a lock that another handle holds reports
START_OPTIONS = {"start_new_session": True}  # a session of its own makes the program the leader of its tree
ZOMBIE_STATES = ("Z", "X")  # what `/proc/<pid>/stat` says of a process that has ended and is not yet reaped
STATE_FIELD = 0  # among the fields after the command name, which may hold anything: field 3 of the record
SESSION_FIELD = 3  # and field 6
START_FIELD = 19  # and field 22
STOP_PASSES = 200  # a member can start another until it is stopped, so the session is walked until it is empty
STOP_PAUSE_SECONDS = 0.01


class ProcessRecord(NamedTuple):
    process: int
    state: str
    session: int
    started: int


@dataclass(eq=False)
class Job:
    """The tree one program leads; the program's process id names its session."""

    kill_on_close: bool = False
    leader: int | None = None
    started: int | None = None  # the leader's start time, which tells it from a later process of its id


@dataclass
class JobState:
    """The one watcher this process starts, and the jobs running in it."""

    guard: threading.Lock
    process: subprocess.Popen[bytes] | None
    running: list[Job]
    interrupted: threading.Event


STATE = JobState(guard=threading.Lock(), process=None, running=[], interrupted=threading.Event())


def short_name(path: Path) -> str:
    """POSIX has no second name of a component."""
    return path.name


def linux_path(path: Path) -> str:
    """The path as a Linux preset's programs read it: here, as it is."""
    return path.as_posix()


def bare_environment() -> dict[str, str]:
    return ENVIRONMENT | {"HOME": str(profile_directory())}


def process_record(process: int) -> ProcessRecord | None:
    """The process's identity, or None where that process id is not in use."""
    try:
        record = Path(f"/proc/{process}/stat").read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    fields = record.rpartition(")")[2].split()
    return ProcessRecord(process, fields[STATE_FIELD], int(fields[SESSION_FIELD]), int(fields[START_FIELD]))


def every_process() -> Iterator[ProcessRecord]:
    for name in os.listdir("/proc"):
        found = process_record(int(name)) if name.isdecimal() else None
        if found is not None:
            yield found


def session_members(leader: int, started: int | None) -> list[ProcessRecord]:
    """What still runs in the leader's session. A later process with the leader's id means that the session ended and
    its id went to another, of which nothing is a member of this tree."""
    records = list(every_process())
    holder = next((each for each in records if each.process == leader), None)
    if holder is not None and holder.started != started:
        return []
    return [each for each in records if each.session == leader and each.state not in ZOMBIE_STATES]


def stop_member(member: ProcessRecord) -> None:
    """Once a descriptor holds the process, no later process can take the signal; what the descriptor holds is checked
    to be the process the walk found."""
    with contextlib.suppress(ProcessLookupError):
        descriptor = os.pidfd_open(member.process)
        try:
            current = process_record(member.process)
            if current is not None and (current.session, current.started) == (member.session, member.started):
                signal.pidfd_send_signal(descriptor, signal.SIGKILL)
        finally:
            os.close(descriptor)


def stop_session(leader: int, started: int | None) -> None:
    for _ in range(STOP_PASSES):
        members = session_members(leader, started)
        if not members:
            return
        for member in members:
            stop_member(member)
        time.sleep(STOP_PAUSE_SECONDS)


def started_watcher() -> subprocess.Popen[bytes]:
    """The process that stops the `kill_on_close` jobs if this one dies before it has: the end of its input tells it."""
    with STATE.guard:
        if STATE.process is None:
            STATE.process = subprocess.Popen([sys.executable, "-B", __file__], env={}, cwd="/", stdin=subprocess.PIPE,
                                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
            atexit.register(end_watcher)
        return STATE.process


def end_watcher() -> None:
    """With every job over, the end of its input tells it that nothing is left to do."""
    if STATE.process is not None:
        with contextlib.suppress(OSError):
            STATE.process.stdin.close()
        STATE.process.wait()


def tell_watcher(word: str, job: Job) -> None:
    watcher = started_watcher()
    with STATE.guard:
        watcher.stdin.write(f"{word} {job.leader} {job.started}\n".encode())
        watcher.stdin.flush()


@contextlib.contextmanager
def job_object(kill_on_close: bool) -> Iterator[Job]:
    """A holder of a tree, left on leaving. Leaving stops nothing, unless `kill_on_close`: then it stops what the tree
    still runs, and the watcher does so if this process is killed first."""
    job = Job(kill_on_close=kill_on_close)
    try:
        yield job
    finally:
        with STATE.guard:
            if job in STATE.running:
                STATE.running.remove(job)
        if kill_on_close:
            stop_job(job)
            if job.started is not None:
                with contextlib.suppress(OSError):
                    tell_watcher("forget", job)


def start_in_job(job: Job, process: subprocess.Popen[bytes]) -> None:
    """Hold a program that `START_OPTIONS` started as a session's leader."""
    job.leader = process.pid
    found = process_record(process.pid)
    job.started = None if found is None else found.started
    if job.kill_on_close and job.started is not None:
        tell_watcher("watch", job)
    with STATE.guard:
        STATE.running.append(job)
    if STATE.interrupted.is_set():
        stop_job(job)


def stop_job(job: Job) -> None:
    """Stop every program of the tree. A tree already gone is what stopping it asks for."""
    if job.leader is not None:
        stop_session(job.leader, job.started)


def stop_on_interrupt(pool: ThreadPoolExecutor) -> None:
    """Ctrl-C reaches only this process, as each tree is a session off the terminal: stop what runs and what would."""
    STATE.interrupted.set()
    pool.shutdown(wait=False, cancel_futures=True)
    with STATE.guard:
        running = list(STATE.running)
    for job in running:
        stop_job(job)


def take_lock(handle: BinaryIO) -> None:
    fcntl.flock(handle.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)


def share_lock(handle: BinaryIO) -> None:
    fcntl.flock(handle.fileno(), fcntl.LOCK_SH | fcntl.LOCK_NB)


def free_lock(handle: BinaryIO) -> None:
    fcntl.flock(handle.fileno(), fcntl.LOCK_UN)


def profile_directory() -> Path:
    """The account's home directory, which the password database gives: no variable moves it."""
    return Path(pwd.getpwuid(os.getuid()).pw_dir)


def creation_time(process: int) -> int | None:
    """When the process started, in clock ticks since boot, or None where that process id is not running."""
    found = process_record(process)
    return None if found is None or found.state in ZOMBIE_STATES else found.started


def watch(lines: Iterator[bytes]) -> None:
    """Hold each job the lines name until it is forgotten, and stop what is left when they end."""
    watched: set[tuple[int, int]] = set()
    for line in lines:
        word, leader, started = line.split()
        (watched.add if word == b"watch" else watched.discard)((int(leader), int(started)))
    for leader, started in watched:
        stop_session(leader, started)


if __name__ == "__main__":
    watch(sys.stdin.buffer)
