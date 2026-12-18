"""Running a program, and Git: what every module that starts one shares (foundation decisions 42 and 44).

This is the lowest layer: it holds the environment a program starts in, the check that keeps its path inside the roots
and the refusal of what could not run.
"""

from __future__ import annotations

import contextlib
import ctypes
import os
import subprocess
import sys
import tempfile
from collections.abc import Callable, Iterable, Iterator, Mapping, Sequence
from concurrent.futures import ThreadPoolExecutor
from ctypes import wintypes
from pathlib import Path
from typing import TypeVar

WINDOWS = Path(r"C:\Windows")
SYSTEM32 = WINDOWS / "System32"
PROGRAM_FILES = Path(r"C:\Program Files")
PROGRAM_FILES_X86 = Path(r"C:\Program Files (x86)")
GIT_ROOT = PROGRAM_FILES / "Git"
GIT = GIT_ROOT / "cmd" / "git.exe"
NODE_ROOT = PROGRAM_FILES / "nodejs"
NODE = NODE_ROOT / "node.exe"
KILL_SECONDS = 30  # how long a stopped tree has to let go of its pipes
CREATE_SUSPENDED = 0x00000004
KERNEL32 = ctypes.WinDLL("kernel32", use_last_error=True)
KERNEL32.GetShortPathNameW.argtypes = (wintypes.LPCWSTR, wintypes.LPWSTR, wintypes.DWORD)
KERNEL32.CreateJobObjectW.argtypes = (ctypes.c_void_p, wintypes.LPCWSTR)
KERNEL32.CreateJobObjectW.restype = wintypes.HANDLE
KERNEL32.AssignProcessToJobObject.argtypes = (wintypes.HANDLE, wintypes.HANDLE)
KERNEL32.TerminateJobObject.argtypes = (wintypes.HANDLE, wintypes.UINT)
KERNEL32.CloseHandle.argtypes = (wintypes.HANDLE,)
NTDLL = ctypes.WinDLL("ntdll")
NTDLL.NtResumeProcess.argtypes = (wintypes.HANDLE,)
Item = TypeVar("Item")
Result = TypeVar("Result")


class Refusal(Exception):
    """What could not run or was refused: the operation that meets it is INCOMPLETE."""


class Timeout(Refusal):
    """A program that ran past its limit and was stopped with everything it started: a stage that meets it fails
    (verification decision 11), and any other caller treats it as a refusal."""


def refusal_line(reason: object) -> str:
    return f"refused: {reason}"


# -- reach -------------------------------------------------------------------------------------------------------------


def short_name(path: Path) -> str:
    """The last component's 8.3 name, or the component itself where it has none."""
    buffer = ctypes.create_unicode_buffer(32768)
    found = KERNEL32.GetShortPathNameW(str(path), buffer, len(buffer))
    return Path(buffer.value).name if found else path.name


def is_spelt_under(path: Path, root: Path) -> bool:
    """Whether the path's text starts with the root's, each component long or 8.3; only the root is looked up."""
    parts, root_parts = path.parts, root.parts
    return len(parts) >= len(root_parts) and all(
        part.casefold() == wanted.casefold()
        or part.casefold() == short_name(Path(*root_parts[:index + 1])).casefold()
        for index, (part, wanted) in enumerate(zip(parts, root_parts)))


def is_inside(path: str | Path, roots: Iterable[Path]) -> bool:
    """Whether the path, junctions followed, is one of the roots or lies under one.

    A path whose text is under no root is answered from the text, so that what lies outside is never opened.
    """
    real_roots = [(root, Path(os.path.realpath(root))) for root in roots]
    spelt = Path(os.path.abspath(path))
    if not any(is_spelt_under(spelt, Path(os.path.abspath(form))) for pair in real_roots for form in pair):
        return False
    resolved = Path(os.path.realpath(path))
    return any(resolved.is_relative_to(real) for _, real in real_roots)


def require_inside(path: str | Path, roots: Iterable[Path]) -> None:
    if not is_inside(path, roots):
        raise Refusal(f"outside the allowed roots, not opened: {path}")


def require_tool(tool: Path, roots: Iterable[Path]) -> Path:
    require_inside(tool, roots)
    if not tool.is_file():
        raise Refusal(f"no such tool: {tool}")
    return tool


# -- running -----------------------------------------------------------------------------------------------------------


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


def with_git(environment: Mapping[str, str]) -> dict[str, str]:
    """The environment with Git's directory on its PATH, for a program that runs git by name."""
    return dict(environment) | {"PATH": f"{environment['PATH']};{GIT.parent}"}


@contextlib.contextmanager
def process_tree(arguments: Sequence[str] | str,
                 **keywords: object) -> Iterator[tuple[subprocess.Popen[bytes], Callable[[], object]]]:
    """A started program, and what stops it with everything it started.

    A job object holds the tree, so a grandchild whose parent has ended is stopped too. The program starts suspended,
    so that it starts nothing before the job holds it.
    """
    job = KERNEL32.CreateJobObjectW(None, None)
    if not job:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        process = subprocess.Popen(arguments, creationflags=CREATE_SUSPENDED, **keywords)
        handle = int(process._handle)
        if not KERNEL32.AssignProcessToJobObject(job, handle) or NTDLL.NtResumeProcess(handle):
            process.kill()
            raise OSError(f"could not hold the program in a job object: {arguments}")
        yield process, lambda: KERNEL32.TerminateJobObject(job, 1)
    finally:
        KERNEL32.CloseHandle(job)


def run(command: Sequence[str | Path] | str, environment: Mapping[str, str], *, cwd: Path | None = None,
        data: bytes = b"", seconds: float = 600) -> subprocess.CompletedProcess[bytes]:
    arguments = command if isinstance(command, str) else [str(part) for part in command]
    try:
        # Popen is not used as a context manager: closing a pipe that something still holds would wait without limit.
        with process_tree(arguments, env=dict(environment), cwd=cwd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE) as (process, stop):
            try:
                output, errors = process.communicate(data, timeout=seconds)
            except subprocess.TimeoutExpired as expired:
                stop()
                with contextlib.suppress(subprocess.TimeoutExpired):
                    process.communicate(timeout=KILL_SECONDS)
                raise Timeout(f"ran past {seconds:g} s and was stopped: {arguments}") from expired
            return subprocess.CompletedProcess(arguments, process.returncode, output, errors)
    except OSError as error:
        raise Refusal(f"could not run {arguments}: {error}") from error


def run_or_refuse(what: str, command: Sequence[str | Path] | str, environment: Mapping[str, str], *,
                  cwd: Path | None = None, data: bytes = b"") -> subprocess.CompletedProcess[bytes]:
    """Run a program that has to succeed."""
    done = run(command, environment, cwd=cwd, data=data)
    if done.returncode != 0:
        raise Refusal(f"{what} failed: {text_of(done.stderr).strip()}")
    return done


def stream(command: Sequence[str | Path], environment: Mapping[str, str], cwd: Path, seconds: float | None = None) -> int:
    """Run a program that writes where this one does, after what this one has written; return its exit code."""
    sys.stdout.flush()
    arguments = [str(part) for part in command]
    with process_tree(arguments, cwd=cwd, env=dict(environment)) as (process, stop):
        try:
            return process.wait(timeout=seconds)
        except subprocess.TimeoutExpired as expired:
            stop()
            with contextlib.suppress(subprocess.TimeoutExpired):
                process.wait(timeout=KILL_SECONDS)
            raise Timeout(f"ran past {seconds:g} s and was stopped: {arguments}") from expired


def parallel_map(function: Callable[[Item], Result], items: Iterable[Item]) -> list[Result]:
    """Each item's result, in the items' order, with no more running at once than there are processors."""
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        return list(pool.map(function, items))


def text_of(output: bytes) -> str:
    return output.decode("utf-8", errors="replace").replace("\r\n", "\n")


# -- git ---------------------------------------------------------------------------------------------------------------


def git(root: Path, *arguments: str) -> str:
    require_tool(GIT, [GIT_ROOT])
    done = run_or_refuse(f"git {' '.join(arguments)}", [GIT, "--no-optional-locks", "-C", root, *arguments],
                         bare_environment())
    # A file name that is not UTF-8 survives the round trip back to the file system.
    return done.stdout.decode("utf-8", errors="surrogateescape")


def report_tree(root: Path) -> None:
    commit = git(root, "rev-parse", "HEAD").strip()
    changes = git(root, "status", "--porcelain").splitlines()
    print(f"commit: {commit}")
    print("tree: not clean" if changes else "tree: clean")
    for change in changes:
        print(f"  {change}")
