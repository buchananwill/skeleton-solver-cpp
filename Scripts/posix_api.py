"""The POSIX twin of `windows_api` (Linux workspace decision 3): where this host keeps what the tooling runs, the
session that holds a program's tree, the per-account lock, the account's home directory and a process's start time,
under that module's names.

A session's id is its leader's process id, which the kernel does not give out again while any process of the session
lives, a zombie included. So a tree is stopped by walking its session, each member by a process descriptor, and never by
`killpg`: that signals one process group, which Ninja's jobs leave, and names by a number nothing holds once the leader
is reaped. `posix_api` run as a program is the watcher, which stands for the console and a job object's closing: it
holds every tree that is running, and stops what it still holds at the end of its input, which is this process's end.
"""

from __future__ import annotations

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

from toolchain_layout import ACCOUNT_FOLDER, ENVIRONMENT, SEARCH_PATH, TOOLCHAIN_FOLDER, USR

USR_ROOT = Path(USR)
GIT_ROOT = USR_ROOT
GIT = GIT_ROOT / "bin" / "git"
NODE_ROOT = USR_ROOT / "local"  # where this host installs Node
NODE = NODE_ROOT / "bin" / "node"
LOCK_FOLDER = ACCOUNT_FOLDER / "lint"  # under the account's home, beside the toolchain
LOCK_HELD_ERRORS = (errno.EWOULDBLOCK, errno.EACCES)  # what a lock that another handle holds reports
START_OPTIONS = {"start_new_session": True}  # a session of its own makes the program the leader of its tree
ZOMBIE_STATES = ("Z", "X")  # what `/proc/<pid>/stat` says of a process that has ended and is not yet reaped
STATE_FIELD = 0  # among the fields after the command name, which may hold anything: field 3 of the record
SESSION_FIELD = 3  # and field 6
START_FIELD = 19  # and field 22
STOP_PASSES = 3000  # a member can start another until it is stopped, so the session is walked until it is empty
STOP_PAUSE_SECONDS = 0.01  # with the passes, at least the 30 s `programs.STOP_SECONDS` gives a tree to end
WATCH_WORD = b"watch"
FORGET_WORD = b"forget"


class ProcessRecord(NamedTuple):
    process: int
    state: str
    session: int
    started: int


class Leader(NamedTuple):
    """A tree's leader: its id names the session, and its start time tells it from a later process of that id."""

    process: int
    started: int


@dataclass
class Job:
    """The tree one program leads, once it is started."""

    leader: Leader | None = None


@dataclass
class WatcherState:
    """The one watcher this process starts, with the first program."""

    guard: threading.Lock
    process: subprocess.Popen[bytes] | None


STATE = WatcherState(guard=threading.Lock(), process=None)


def short_name(path: Path) -> str:
    """POSIX has no second name of a component."""
    return path.name


def linux_path(path: Path) -> str:
    """The path as a Linux preset's programs read it: here, as it is."""
    return path.as_posix()


def bare_environment() -> dict[str, str]:
    """The toolchain's programs come before the host's, `llvm-symbolizer` among them (SSC.D519)."""
    home = profile_directory()
    return ENVIRONMENT | {"PATH": f"{(home / TOOLCHAIN_FOLDER).as_posix()}/bin:{SEARCH_PATH}", "HOME": str(home)}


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


def session_members(leader: Leader) -> list[ProcessRecord]:
    """What still runs in the leader's session. A later process with the leader's id means that the session ended and
    its id went to another, of which nothing is a member of this tree."""
    records = list(every_process())
    holder = next((each for each in records if each.process == leader.process), None)
    if holder is not None and holder.started != leader.started:
        return []
    return [each for each in records if each.session == leader.process and each.state not in ZOMBIE_STATES]


def stop_member(member: ProcessRecord) -> None:
    """Once a descriptor holds the process, no later process can take the signal, and what it holds is checked to be of
    the session the walk found, whose id nothing outside it can hold. What cannot be stopped now waits for the next
    walk, which `stop_session` bounds and reports."""
    with contextlib.suppress(OSError):
        descriptor = os.pidfd_open(member.process)
        try:
            current = process_record(member.process)
            if current is not None and current.session == member.session:
                signal.pidfd_send_signal(descriptor, signal.SIGKILL)
        finally:
            os.close(descriptor)


def stop_session(leader: Leader) -> None:
    """Walk the session until it is empty; a session that outlasts the walks is an error the caller hears."""
    for _ in range(STOP_PASSES):
        members = session_members(leader)
        if not members:
            return
        for member in members:
            stop_member(member)
        time.sleep(STOP_PAUSE_SECONDS)
    raise OSError(f"the session of process {leader.process} still runs after {STOP_PASSES} walks")


def watcher_input() -> BinaryIO:
    """What tells the watcher, started if it is not yet: the guard is held. Nothing else holds this pipe, so its end is
    this process's, however this process ends."""
    if STATE.process is None:
        STATE.process = subprocess.Popen([sys.executable, "-B", __file__], env={}, cwd="/", stdin=subprocess.PIPE,
                                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                         start_new_session=True)
    return STATE.process.stdin


def tell_watcher(word: bytes, leader: Leader) -> None:
    with STATE.guard:
        told = watcher_input()
        told.write(b"%b %d %d\n" % (word, leader.process, leader.started))
        told.flush()


@contextlib.contextmanager
def job_object(kill_on_close: bool) -> Iterator[Job]:
    """A holder of a tree, left on leaving. Leaving stops nothing, unless `kill_on_close`; the watcher holds the tree
    until then, so nothing of it outlives this process while the block runs."""
    job = Job()
    try:
        yield job
    finally:
        if kill_on_close:
            stop_job(job)
        if job.leader is not None:
            with contextlib.suppress(OSError, ValueError):
                tell_watcher(FORGET_WORD, job.leader)


def start_in_job(job: Job, process: subprocess.Popen[bytes]) -> None:
    """Hold a program that `START_OPTIONS` started as a session's leader, and not yet reaped, so it has a record. An
    interrupt has closed the watcher's input: a program started after it is stopped at once."""
    job.leader = Leader(process.pid, process_record(process.pid).started)
    try:
        tell_watcher(WATCH_WORD, job.leader)
    except ValueError:
        stop_job(job)


def stop_job(job: Job) -> None:
    """Stop every program of the tree. A tree already gone is what stopping it asks for."""
    if job.leader is not None:
        stop_session(job.leader)


def stop_on_interrupt(pool: ThreadPoolExecutor) -> None:
    """Ctrl-C reaches only this process, as each tree is a session off the terminal: the end of the watcher's input
    stops what runs, and the pool starts no more."""
    pool.shutdown(wait=False, cancel_futures=True)
    with STATE.guard:
        watcher_input().close()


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
    """Hold each leader the lines name until they forget it, and stop what is left when they end."""
    watched: set[Leader] = set()
    for line in lines:
        word, process, started = line.split()
        leader = Leader(int(process), int(started))
        if word == WATCH_WORD:
            watched.add(leader)
        elif word == FORGET_WORD:
            watched.discard(leader)
    for leader in watched:
        with contextlib.suppress(OSError):
            stop_session(leader)


if __name__ == "__main__":
    watch(sys.stdin.buffer)
