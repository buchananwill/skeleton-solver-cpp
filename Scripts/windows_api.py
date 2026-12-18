"""The Win32 calls the tooling makes: a path's 8.3 name, and the job object that holds a program's tree."""

from __future__ import annotations

import contextlib
import ctypes
import subprocess
from collections.abc import Iterator
from ctypes import wintypes
from pathlib import Path

CREATE_SUSPENDED = 0x00000004
STATUS_SUCCESS = 0
PATH_CAPACITY = 32768  # the longest path Windows takes, in characters
STOPPED_EXIT = 1  # what a stopped program's exit code is
KERNEL32 = ctypes.WinDLL("kernel32", use_last_error=True)
KERNEL32.GetShortPathNameW.argtypes = (wintypes.LPCWSTR, wintypes.LPWSTR, wintypes.DWORD)
KERNEL32.CreateJobObjectW.argtypes = (ctypes.c_void_p, wintypes.LPCWSTR)
KERNEL32.CreateJobObjectW.restype = wintypes.HANDLE
KERNEL32.AssignProcessToJobObject.argtypes = (wintypes.HANDLE, wintypes.HANDLE)
KERNEL32.TerminateJobObject.argtypes = (wintypes.HANDLE, wintypes.UINT)
KERNEL32.CloseHandle.argtypes = (wintypes.HANDLE,)
NTDLL = ctypes.WinDLL("ntdll")
NTDLL.NtResumeProcess.argtypes = (wintypes.HANDLE,)


def short_name(path: Path) -> str:
    """The last component's 8.3 name, or the component itself where it has none."""
    buffer = ctypes.create_unicode_buffer(PATH_CAPACITY)
    found = KERNEL32.GetShortPathNameW(str(path), buffer, len(buffer))
    return Path(buffer.value).name if found else path.name


@contextlib.contextmanager
def job_object() -> Iterator[int]:
    """A job object, closed on leaving; closing it stops nothing."""
    job = KERNEL32.CreateJobObjectW(None, None)
    if not job:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        yield job
    finally:
        KERNEL32.CloseHandle(job)


def start_in_job(job: int, process: subprocess.Popen[bytes]) -> None:
    """Put a program that was started suspended into the job, then let it run."""
    # Popen has no public handle and closes the first thread's, so the undocumented NtResumeProcess resumes the process.
    handle = int(process._handle)
    if not KERNEL32.AssignProcessToJobObject(job, handle):
        raise ctypes.WinError(ctypes.get_last_error())
    status = NTDLL.NtResumeProcess(handle)
    if status != STATUS_SUCCESS:
        raise OSError(f"NtResumeProcess failed with status {status & 0xFFFFFFFF:#010x}")


def stop_job(job: int) -> None:
    """Stop every program the job holds."""
    KERNEL32.TerminateJobObject(job, STOPPED_EXIT)
