"""Where Windows keeps what the tooling runs, and the Win32 calls it makes: a path's 8.3 name, the job object that holds a
program's tree, the per-account lock, the user's profile directory and a process's creation time."""

from __future__ import annotations

import contextlib
import ctypes
import errno
import msvcrt
import os
import subprocess
import tempfile
from collections.abc import Iterator
from concurrent.futures import ThreadPoolExecutor
from ctypes import wintypes
from pathlib import Path
from typing import BinaryIO

from toolchain_layout import LLVM_VERSION

WINDOWS = Path(r"C:\Windows")
SYSTEM32 = WINDOWS / "System32"
PROGRAM_FILES = Path(r"C:\Program Files")
PROGRAM_FILES_X86 = Path(r"C:\Program Files (x86)")
GIT_ROOT = PROGRAM_FILES / "Git"
GIT = GIT_ROOT / "cmd" / "git.exe"
NODE_ROOT = PROGRAM_FILES / "nodejs"
NODE = NODE_ROOT / "node.exe"
WSL = SYSTEM32 / "wsl.exe"
WINDOWS_LLVM = Path(rf"C:\Toolchains\llvm-{LLVM_VERSION}")
VISUAL_STUDIO_LLVM = Path("VC") / "Tools" / "Llvm"  # under the installation: another LLVM
LOCK_FOLDER = Path("AppData") / "Local" / "Temp" / "skeleton-solver-lint"  # under the account's profile
LOCK_HELD_ERRORS = (errno.EACCES, errno.EDEADLK)  # what a lock that another handle holds reports

CREATE_SUSPENDED = 0x00000004
START_OPTIONS = {"creationflags": CREATE_SUSPENDED}  # so that it starts nothing before the job holds it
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
KERNEL32.WaitForSingleObject.argtypes = (wintypes.HANDLE, wintypes.DWORD)
KERNEL32.WaitForSingleObject.restype = wintypes.DWORD
KERNEL32.GetProcessTimes.argtypes = (wintypes.HANDLE, *(ctypes.POINTER(wintypes.FILETIME),) * 4)
KERNEL32.SetInformationJobObject.argtypes = (wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p, wintypes.DWORD)
KERNEL32.GetCurrentProcess.restype = wintypes.HANDLE
ADVAPI32 = ctypes.WinDLL("advapi32", use_last_error=True)
ADVAPI32.OpenProcessToken.argtypes = (wintypes.HANDLE, wintypes.DWORD, ctypes.POINTER(wintypes.HANDLE))
USERENV = ctypes.WinDLL("userenv", use_last_error=True)
USERENV.GetUserProfileDirectoryW.argtypes = (wintypes.HANDLE, wintypes.LPWSTR, ctypes.POINTER(wintypes.DWORD))

PROCESS_QUERY_LIMITED_INFORMATION = 0x1000
SYNCHRONIZE = 0x00100000
WAIT_TIMEOUT = 258
TOKEN_QUERY = 0x0008
JOB_OBJECT_EXTENDED_LIMIT_INFORMATION = 9
JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE = 0x2000


class BasicLimits(ctypes.Structure):  # JOBOBJECT_BASIC_LIMIT_INFORMATION
    _fields_ = [("process_time", ctypes.c_int64), ("job_time", ctypes.c_int64), ("flags", wintypes.DWORD),
                ("least_working_set", ctypes.c_size_t), ("most_working_set", ctypes.c_size_t),
                ("active_processes", wintypes.DWORD), ("affinity", ctypes.c_size_t),
                ("priority_class", wintypes.DWORD), ("scheduling_class", wintypes.DWORD)]


class ExtendedLimits(ctypes.Structure):  # JOBOBJECT_EXTENDED_LIMIT_INFORMATION
    _fields_ = [("basic", BasicLimits), ("io_counters", ctypes.c_uint64 * 6), ("process_memory", ctypes.c_size_t),
                ("job_memory", ctypes.c_size_t), ("peak_process_memory", ctypes.c_size_t),
                ("peak_job_memory", ctypes.c_size_t)]


def windows_llvm_tool(name: str) -> Path:
    return WINDOWS_LLVM / "bin" / f"{name}.exe"


def windows_other_llvms(installation: Path) -> list[str]:
    """Visual Studio's LLVM, links followed, as the one other LLVM a Windows path may lead into."""
    return [os.path.realpath(installation / VISUAL_STUDIO_LLVM)]


def linux_path(path: Path) -> str:
    """The path as a Linux preset's programs read it: in WSL, through the drive's mount."""
    return f"/mnt/{path.drive[0].lower()}/" + "/".join(path.parts[1:])


def bare_environment() -> dict[str, str]:
    temporary = tempfile.gettempdir()
    return {
        "SystemRoot": str(WINDOWS),
        "windir": str(WINDOWS),
        "SystemDrive": WINDOWS.drive,
        "ComSpec": str(SYSTEM32 / "cmd.exe"),
        "PATH": str(SYSTEM32),
        "ProgramFiles": str(PROGRAM_FILES),
        "ProgramFiles(x86)": str(PROGRAM_FILES_X86),
        "ProgramW6432": str(PROGRAM_FILES),
        "TEMP": temporary,
        "TMP": temporary,
        "PROCESSOR_ARCHITECTURE": "AMD64",
        "NUMBER_OF_PROCESSORS": str(os.cpu_count()),
    }


def short_name(path: Path) -> str:
    """The last component's 8.3 name, or the component itself where it has none."""
    buffer = ctypes.create_unicode_buffer(PATH_CAPACITY)
    found = KERNEL32.GetShortPathNameW(str(path), buffer, len(buffer))
    return Path(buffer.value).name if found else path.name


def limit_to_the_job_s_life(job: int) -> None:
    """Have the job stop what it holds when its last handle closes."""
    limits = ExtendedLimits()
    limits.basic.flags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    if not KERNEL32.SetInformationJobObject(job, JOB_OBJECT_EXTENDED_LIMIT_INFORMATION, ctypes.byref(limits),
                                            ctypes.sizeof(limits)):
        raise ctypes.WinError(ctypes.get_last_error())


@contextlib.contextmanager
def job_object(kill_on_close: bool) -> Iterator[int]:
    """A job object, closed on leaving. Closing it stops nothing, unless `kill_on_close`: then its last handle's
    closing stops every program it holds, which the system does too when this process is killed."""
    job = KERNEL32.CreateJobObjectW(None, None)
    if not job:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        if kill_on_close:
            limit_to_the_job_s_life(job)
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


def stop_on_interrupt(_pool: ThreadPoolExecutor) -> None:
    """The console has already given Ctrl-C to every program it holds."""


def take_lock(handle: BinaryIO) -> None:
    handle.seek(0)
    msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)


def free_lock(handle: BinaryIO) -> None:
    handle.seek(0)
    msvcrt.locking(handle.fileno(), msvcrt.LK_UNLCK, 1)


def profile_directory() -> Path:
    """The account's profile directory, which the system reads for the process's token. The shell's known folders are
    not used: they expand the caller's USERPROFILE."""
    token = wintypes.HANDLE()
    if not ADVAPI32.OpenProcessToken(KERNEL32.GetCurrentProcess(), TOKEN_QUERY, ctypes.byref(token)):
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        buffer = ctypes.create_unicode_buffer(PATH_CAPACITY)
        size = wintypes.DWORD(len(buffer))
        if not USERENV.GetUserProfileDirectoryW(token, buffer, ctypes.byref(size)):
            raise ctypes.WinError(ctypes.get_last_error())
        return Path(buffer.value)
    finally:
        KERNEL32.CloseHandle(token)


def creation_time(process: int) -> int | None:
    """When the process started, in 100 ns ticks, or None where that process id is not running."""
    handle = KERNEL32.OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, False, process)
    if not handle:
        return None
    try:
        created, exited, kernel, user = (wintypes.FILETIME() for _ in range(4))
        # An ended process can still have an open handle and an exit code of STILL_ACTIVE.
        if KERNEL32.WaitForSingleObject(handle, 0) != WAIT_TIMEOUT:
            return None
        times = (ctypes.byref(each) for each in (created, exited, kernel, user))
        if not KERNEL32.GetProcessTimes(handle, *times):
            return None
        return created.dwHighDateTime << 32 | created.dwLowDateTime
    finally:
        KERNEL32.CloseHandle(handle)
