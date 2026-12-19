"""The machine-wide lock on lint's clang stage: lint decisions 86 to 93.

One run at a time takes the lock, whatever its worktree. The operating system holds it for the process, so it never
outlives its holder and nothing ever breaks it. The holder's record is only what a waiter prints.
"""

from __future__ import annotations

import contextlib
import errno
import json
import msvcrt
import os
import time
from collections.abc import Iterator
from datetime import datetime, timezone
from pathlib import Path
from typing import BinaryIO, NamedTuple

import windows_api
from programs import Refusal

LOCK_FOLDER = windows_api.local_application_data() / "Temp" / "skeleton-solver-lint"
LOCK_FILE = "lint.lock"
RECORD_FILE = "holder.txt"
WAIT_SECONDS = 3600.0  # lint decision 91, §5 question 2
RETRY_SECONDS = 1.0
RECORD_ATTEMPTS = 50  # a waiter that reads the record holds it open for an instant, and a rename waits for it
RECORD_PAUSE_SECONDS = 0.02
HELD_ERRORS = (errno.EACCES, errno.EDEADLK)  # what a lock that another handle holds reports


class Holder(NamedTuple):
    process: int
    created: int  # the process's creation time, in the system's 100 ns ticks
    root: str  # the root the run lints
    since: str  # when it took the lock, UTC


def describe(holder: Holder | None) -> str:
    if holder is None:
        return "a run with no current record"
    return f"process {holder.process} linting {holder.root} since {holder.since}"


def read_holder(folder: Path) -> Holder | None:
    """The holder the record names, or None where it is empty, unreadable or names a process that is not that one."""
    try:
        holder = Holder(**json.loads((folder / RECORD_FILE).read_text(encoding="utf-8")))
    except (OSError, ValueError, TypeError):
        return None
    return holder if windows_api.creation_time(holder.process) == holder.created else None


def write_record(folder: Path, holder: Holder | None) -> None:
    """Replace the record whole, written beside it and renamed over it."""
    beside = folder / f"{RECORD_FILE}.new"
    beside.write_text("" if holder is None else json.dumps(holder._asdict()), encoding="utf-8")
    for attempt in range(RECORD_ATTEMPTS):
        try:
            os.replace(beside, folder / RECORD_FILE)
            return
        except PermissionError:
            if attempt == RECORD_ATTEMPTS - 1:
                raise
            time.sleep(RECORD_PAUSE_SECONDS)


def try_lock(handle: BinaryIO) -> bool:
    handle.seek(0)
    try:
        msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
    except OSError as error:
        if error.errno not in HELD_ERRORS:
            raise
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
        if remaining <= 0:
            raise Refusal(f"waited {WAIT_SECONDS:g} s for clang, held by {description}")
        time.sleep(min(RETRY_SECONDS, remaining))


@contextlib.contextmanager
def held(root: Path) -> Iterator[None]:
    """Hold the lock, waiting for it, for the block; the record names this run only while it does."""
    try:
        LOCK_FOLDER.mkdir(parents=True, exist_ok=True)
        handle = (LOCK_FOLDER / LOCK_FILE).open("a+b")
    except OSError as error:
        raise Refusal(f"the lint lock in {LOCK_FOLDER} cannot be opened: {error}") from error
    with handle:  # closing it frees the lock
        wait_for(handle, LOCK_FOLDER)
        created = windows_api.creation_time(os.getpid())
        if created is None:
            raise Refusal("this process's creation time cannot be read, so the lint lock cannot name its holder")
        since = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
        write_record(LOCK_FOLDER, Holder(os.getpid(), created, str(root), since))
        try:
            yield
        finally:
            write_record(LOCK_FOLDER, None)
