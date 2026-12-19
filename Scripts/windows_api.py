"""The Win32 calls the tooling makes: a path's 8.3 name, the job object that holds a program's tree, the user's local
application data folder and a process's creation time."""

from __future__ import annotations

import contextlib
import ctypes
import subprocess
import uuid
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
KERNEL32.OpenProcess.argtypes = (wintypes.DWORD, wintypes.BOOL, wintypes.DWORD)
KERNEL32.OpenProcess.restype = wintypes.HANDLE
KERNEL32.GetExitCodeProcess.argtypes = (wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD))
KERNEL32.GetProcessTimes.argtypes = (wintypes.HANDLE, *(ctypes.POINTER(wintypes.FILETIME),) * 4)
SHELL32 = ctypes.WinDLL("shell32")
SHELL32.SHGetKnownFolderPath.argtypes = (ctypes.c_void_p, wintypes.DWORD, wintypes.HANDLE,
                                         ctypes.POINTER(ctypes.c_void_p))
OLE32 = ctypes.WinDLL("ole32")
OLE32.CoTaskMemFree.argtypes = (ctypes.c_void_p,)

PROCESS_QUERY_LIMITED_INFORMATION = 0x1000
STILL_ACTIVE = 259  # the exit code a process that has not ended reports
FOLDERID_LOCAL_APP_DATA = uuid.UUID("F1B32785-6FBA-4FCF-9D55-7B8E7F157091").bytes_le  # the GUID's in-memory layout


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


def local_application_data() -> Path:
    """The user's local application data folder, which the shell names and no environment variable can redirect."""
    folder = ctypes.c_void_p()
    status = SHELL32.SHGetKnownFolderPath(FOLDERID_LOCAL_APP_DATA, 0, None, ctypes.byref(folder))
    try:
        if status != STATUS_SUCCESS:
            raise OSError(f"SHGetKnownFolderPath failed with status {status & 0xFFFFFFFF:#010x}")
        return Path(ctypes.wstring_at(folder.value))
    finally:
        OLE32.CoTaskMemFree(folder)


def creation_time(process: int) -> int | None:
    """When the process started, in 100 ns ticks, or None where that process id is not running."""
    handle = KERNEL32.OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, False, process)
    if not handle:
        return None
    try:
        code = wintypes.DWORD()
        created, exited, kernel, user = (wintypes.FILETIME() for _ in range(4))
        # A process that has ended stays openable while any handle to it is open, so its exit code says whether it runs.
        if not KERNEL32.GetExitCodeProcess(handle, ctypes.byref(code)) or code.value != STILL_ACTIVE:
            return None
        times = (ctypes.byref(each) for each in (created, exited, kernel, user))
        if not KERNEL32.GetProcessTimes(handle, *times):
            return None
        return created.dwHighDateTime << 32 | created.dwLowDateTime
    finally:
        KERNEL32.CloseHandle(handle)
