"""Running a program, and Git: what every module that starts one shares (foundation decisions 42 and 44).

This is the lowest layer: it holds the environment a program starts in, the check that keeps its path inside the roots
and the refusal of what could not run.
"""

from __future__ import annotations

import os
import subprocess
import sys
import tempfile
from collections.abc import Callable, Iterable, Mapping, Sequence
from concurrent.futures import ThreadPoolExecutor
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


def is_inside(path: str | Path, roots: Iterable[Path]) -> bool:
    """Whether the path, junctions followed, is one of the roots or lies under one."""
    resolved = Path(os.path.realpath(path))
    return any(resolved.is_relative_to(os.path.realpath(root)) for root in roots)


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


def kill_tree(process: subprocess.Popen[bytes]) -> None:
    """Stop a program and everything it started, so that no grandchild is left holding its pipes."""
    subprocess.run([SYSTEM32 / "taskkill.exe", "/T", "/F", "/PID", str(process.pid)], env=bare_environment(),
                   capture_output=True, check=False)
    process.kill()


def run(command: Sequence[str | Path] | str, environment: Mapping[str, str], *, cwd: Path | None = None,
        data: bytes = b"", seconds: float = 600) -> subprocess.CompletedProcess[bytes]:
    arguments = command if isinstance(command, str) else [str(part) for part in command]
    try:
        with subprocess.Popen(arguments, env=dict(environment), cwd=cwd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                              stderr=subprocess.PIPE) as process:
            try:
                output, errors = process.communicate(data, timeout=seconds)
            except subprocess.TimeoutExpired as expired:
                kill_tree(process)
                process.communicate()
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
    with subprocess.Popen(arguments, cwd=cwd, env=dict(environment)) as process:
        try:
            return process.wait(timeout=seconds)
        except subprocess.TimeoutExpired as expired:
            kill_tree(process)
            process.wait()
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
