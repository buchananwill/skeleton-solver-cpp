"""The per-user lock on lint's clang stage: lint decisions 86 to 93, and Linux workspace decision 4.

One run at a time takes the lock, whatever its worktree. The operating system holds it for the process, so it never
outlives its holder and nothing ever breaks it. The holder's record is only what a waiter prints.
"""

from __future__ import annotations

import contextlib
import errno
import json
import os
import time
from collections.abc import Callable, Iterator
from datetime import datetime, timezone
from functools import partial
from pathlib import Path
from typing import BinaryIO, NamedTuple, TypeVar

from hosts import IS_WINDOWS
from programs import Refusal, host_api

if IS_WINDOWS:
    import msvcrt

    LOCK_FOLDER = Path("AppData") / "Local" / "Temp" / "skeleton-solver-lint"  # under the account's profile
    HELD_ERRORS = (errno.EACCES, errno.EDEADLK)  # what a lock that another handle holds reports
else:
    import fcntl

    LOCK_FOLDER = Path(".local") / "share" / "skeleton-solver" / "lint"  # under the account's home, beside the toolchain
    HELD_ERRORS = (errno.EWOULDBLOCK, errno.EACCES)  # what a lock that another handle holds reports
LOCK_FILE = "lint.lock"
RECORD_FILE = "holder.txt"
WAIT_SECONDS = 3600.0  # lint decision 91 (SSC.D310)
RETRY_SECONDS = 1.0
RECORD_ATTEMPTS = 50  # a read and a rename of the record each hold it for an instant, and the other tries again
RECORD_PAUSE_SECONDS = 0.02
Result = TypeVar("Result")


class Holder(NamedTuple):
    process: int
    created: int  # the process's creation time, in the system's own ticks
    root: str  # the root the run lints
    since: str  # when it took the lock, UTC


def describe(holder: Holder | None) -> str:
    if holder is None:
        return "a run with no current record"
    return f"process {holder.process} linting {holder.root} since {holder.since}"


def read_holder(folder: Path) -> Holder | None:
    """The holder the record names, or None where it cannot be read, is malformed or names a process that is not that
    one. The record only serves the waiting line, so no fault of it refuses."""
    try:
        text = persisting(partial((folder / RECORD_FILE).read_text, encoding="utf-8"))
        holder = Holder(**json.loads(text))
    except (OSError, ValueError, TypeError, RecursionError):
        return None
    if type(holder.process) is not int or not 0 < holder.process <= 0xFFFFFFFF:
        return None
    if type(holder.created) is not int or not 0 < holder.created < 1 << 64:
        return None
    if not all(isinstance(field, str) and field.isprintable() and field for field in (holder.root, holder.since)):
        return None
    return holder if host_api.creation_time(holder.process) == holder.created else None


def write_record(folder: Path, holder: Holder | None) -> None:
    """Replace the record whole, written beside it and renamed over it."""
    beside = folder / f"{RECORD_FILE}.new"
    try:
        replace_record(beside, folder / RECORD_FILE, holder)
    except OSError as error:
        raise Refusal(f"cannot write the lint holder record in {folder}: {error}") from error


def replace_record(beside: Path, record: Path, holder: Holder | None) -> None:
    beside.write_text("" if holder is None else json.dumps(holder._asdict()), encoding="utf-8")
    persisting(partial(os.replace, beside, record))


def persisting(action: Callable[[], Result]) -> Result:
    """The action's result, tried again while another process has the record open or is replacing it."""
    for _ in range(RECORD_ATTEMPTS - 1):
        try:
            return action()
        except PermissionError:
            time.sleep(RECORD_PAUSE_SECONDS)
    return action()


def take_without_waiting(handle: BinaryIO) -> None:
    if IS_WINDOWS:
        handle.seek(0)
        msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
    else:
        fcntl.flock(handle.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)


def try_lock(handle: BinaryIO) -> bool:
    try:
        take_without_waiting(handle)
    except OSError as error:
        if error.errno not in HELD_ERRORS:
            raise Refusal(f"cannot take the lint lock: {error}") from error
        return False
    return True


def wait_for(handle: BinaryIO, folder: Path) -> None:
    """Take the lock, retrying and saying why it waits, or refuse once the wait is past."""
    deadline = time.monotonic() + WAIT_SECONDS
    last = None
    while not try_lock(handle):
        description = describe(read_holder(folder))
        if description != last:
            print(f"waiting for clang: held by {description}", flush=True)
            last = description
        remaining = deadline - time.monotonic()
        if remaining > 0:
            time.sleep(min(RETRY_SECONDS, remaining))
        if time.monotonic() >= deadline:
            raise Refusal(f"waited {WAIT_SECONDS:g} s for clang, held by {description}")


def unlock(handle: BinaryIO) -> None:
    """Free the lock now: after a mere close, Windows does not say when it is free."""
    with contextlib.suppress(OSError):  # the close that follows frees it
        if IS_WINDOWS:
            handle.seek(0)
            msvcrt.locking(handle.fileno(), msvcrt.LK_UNLCK, 1)
        else:
            fcntl.flock(handle.fileno(), fcntl.LOCK_UN)


def lock_folder() -> Path:
    """Where the account's lock stands, which no environment variable moves."""
    return host_api.profile_directory() / LOCK_FOLDER


@contextlib.contextmanager
def held(root: Path) -> Iterator[None]:
    """Hold the lock, waiting for it, for the block; the record names this run only while it does."""
    try:
        folder = lock_folder()
        folder.mkdir(parents=True, exist_ok=True)
        handle = (folder / LOCK_FILE).open("a+b")
    except OSError as error:
        raise Refusal(f"the lint lock cannot be opened: {error}") from error
    with handle:
        wait_for(handle, folder)
        try:
            created = host_api.creation_time(os.getpid())
            if created is None:
                raise Refusal("this process's creation time cannot be read, so the lint lock cannot name its holder")
            since = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
            write_record(folder, Holder(os.getpid(), created, str(root), since))
            try:
                yield
            finally:
                # What the block reports or raises stands: a record left behind names no holder once this process ends.
                with contextlib.suppress(Refusal):
                    write_record(folder, None)
        finally:
            unlock(handle)
