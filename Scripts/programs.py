"""Running a program, and Git: what every module that starts one shares (foundation decisions 42 and 44).

This is the lowest layer: it holds the environment a program starts in, the check that keeps its path inside the roots
and the refusal of what could not run.
"""

from __future__ import annotations

import contextlib
import os
import subprocess
import sys
import traceback
from collections.abc import Callable, Iterable, Iterator, Mapping, Sequence
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple, TypeVar

import hosts
from verdicts import Verdict

STOP_SECONDS = 30  # how long a stopped tree has to end and let go of its pipes
CLOSED_TREE = "ue-src"  # retired and closed to every agent (SSC.D51, SSC.D98)
Item = TypeVar("Item")
Result = TypeVar("Result")


class Refusal(Exception):
    """What could not run or was refused: the operation that meets it is INCOMPLETE."""


class Timeout(Refusal):
    """A program that ran past its limit and was stopped with everything it started: a stage that meets it fails
    (verification decision 11), and any other caller treats it as a refusal."""


def refusal_line(reason: object) -> str:
    return f"refused: {reason}"


def unforeseen_lines(what: str) -> list[str]:
    """The exception being handled, as its trace and a refusal of what it stopped."""
    return [*traceback.format_exc().splitlines(), refusal_line(f"the {what} could not run to its end")]


def stopped_line(seconds: float, what: object) -> str:
    return f"ran past {seconds:g} s and was stopped: {what}"


# -- reach -------------------------------------------------------------------------------------------------------------


def is_spelt_under(path: Path, root: Path) -> bool:
    """Whether the path's text starts with the root's, each component long or 8.3; only the root is looked up."""
    parts, root_parts = path.parts, root.parts
    return len(parts) >= len(root_parts) and all(
        is_spelling_of(part, wanted, Path(*root_parts[:index + 1]))
        for index, (part, wanted) in enumerate(zip(parts, root_parts)))


def is_spelling_of(part: str, component: str, prefix: Path) -> bool:
    """Whether the part is the prefix's last component, by its long name or its 8.3 one."""
    return part.casefold() == component.casefold() or part.casefold() == hosts.host_api.short_name(prefix).casefold()


def is_inside(path: str | Path, roots: Iterable[Path]) -> bool:
    """Whether the path, junctions followed, is one of the roots or lies under one.

    A path whose text is under no root is answered from the text, so that what lies outside is never opened.
    """
    given_roots = list(roots)
    real_roots = [Path(os.path.realpath(root)) for root in given_roots]
    spelt = Path(os.path.abspath(path))
    if not any(is_spelt_under(spelt, Path(os.path.abspath(root))) for root in (*given_roots, *real_roots)):
        return False
    resolved = Path(os.path.realpath(path))
    return any(resolved.is_relative_to(root) for root in real_roots)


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
    return hosts.host_api.bare_environment()


def with_git(environment: Mapping[str, str]) -> dict[str, str]:
    """The environment with Git's directory on its PATH, for a program that runs git by name."""
    return dict(environment) | {"PATH": f"{environment['PATH']}{os.pathsep}{hosts.host_api.GIT.parent}"}


@contextlib.contextmanager
def process_tree(arguments: Sequence[str] | str, seconds: float | None, kill_on_close: bool = False,
                 **keywords: object) -> Iterator[subprocess.Popen[bytes]]:
    """A started program, stopped with everything it started if the block leaves by an exception. The block's running
    past `seconds` is a Timeout.

    A job object on Windows and a session elsewhere holds the tree, so a grandchild whose parent has ended is stopped
    too. On Windows the program starts suspended, so that it starts nothing before the job holds it. With
    `kill_on_close`, nothing of the tree outlives the block or this process; elsewhere a watcher also stops a tree whose
    block this process's death ended, as the console's closing does on Windows.
    """
    with hosts.host_api.job_object(kill_on_close) as job:
        # Popen is not used as a context manager: closing a pipe that something still holds would wait without limit.
        process = subprocess.Popen(arguments, **hosts.host_api.START_OPTIONS, **keywords)
        try:
            hosts.host_api.start_in_job(job, process)
        except BaseException:
            process.kill()
            raise
        try:
            yield process
        except BaseException as stopped:
            hosts.host_api.stop_job(job)
            with contextlib.suppress(subprocess.TimeoutExpired):
                process.communicate(timeout=STOP_SECONDS)
            if isinstance(stopped, subprocess.TimeoutExpired):
                raise Timeout(stopped_line(seconds, arguments)) from stopped
            raise


def run(command: Sequence[str | Path] | str, environment: Mapping[str, str], *, cwd: Path | None = None,
        data: bytes = b"", seconds: float = 600, kill_on_close: bool = False) -> subprocess.CompletedProcess[bytes]:
    arguments = command if isinstance(command, str) else [str(part) for part in command]
    try:
        with process_tree(arguments, seconds, kill_on_close, env=dict(environment), cwd=cwd, stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE) as process:
            output, errors = process.communicate(data, timeout=seconds)
        return subprocess.CompletedProcess(arguments, process.returncode, output, errors)
    except OSError as error:
        raise Refusal(f"could not run {arguments}: {error}") from error


def run_or_refuse(what: str, command: Sequence[str | Path] | str, environment: Mapping[str, str], *,
                  cwd: Path | None = None, data: bytes = b"") -> subprocess.CompletedProcess[bytes]:
    """Run a program that has to succeed."""
    done = run(command, environment, cwd=cwd, data=data)
    require_succeeded(what, done)
    return done


def require_succeeded(what: str, done: subprocess.CompletedProcess[bytes]) -> None:
    """A program that ran and had to succeed, wherever it ran."""
    if done.returncode != 0:
        raise Refusal(f"{what} failed: {text_of(done.stderr).strip()}")


def stream(command: Sequence[str | Path], environment: Mapping[str, str], cwd: Path, seconds: float | None = None) -> int:
    """Run a program that writes where this one does, after what this one has written; return its exit code."""
    sys.stdout.flush()
    arguments = [str(part) for part in command]
    with process_tree(arguments, seconds, cwd=cwd, env=dict(environment)) as process:
        return process.wait(timeout=seconds)


def parallel_map(function: Callable[[Item], Result], items: Iterable[Item]) -> list[Result]:
    """Each item's result, in the items' order, with no more running at once than there are processors."""
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        try:
            return list(pool.map(function, items))
        except KeyboardInterrupt:
            hosts.host_api.stop_on_interrupt(pool)
            raise


def text_of(output: bytes) -> str:
    return output.decode("utf-8", errors="replace").replace("\r\n", "\n")


def output_of(done: subprocess.CompletedProcess[bytes]) -> str:
    """Both streams of a program that ran, the standard one first."""
    return text_of(done.stdout) + text_of(done.stderr)


# -- git ---------------------------------------------------------------------------------------------------------------


def git(root: Path, *arguments: str) -> str:
    require_tool(hosts.host_api.GIT, [hosts.host_api.GIT_ROOT])
    command = [hosts.host_api.GIT, "--no-optional-locks", "-C", root, *arguments]
    done = run_or_refuse(f"git {' '.join(arguments)}", command, bare_environment())
    # A file name that is not UTF-8 survives the round trip back to the file system.
    return done.stdout.decode("utf-8", errors="surrogateescape")


def status_paths(line: str) -> list[str]:
    """The paths a line of `git status --porcelain` names, a rename's both."""
    return [name.strip('"') for name in line[3:].split(" -> ")]


class TreeState(NamedTuple):
    commit: str
    changes: tuple[str, ...]  # `git status --porcelain`'s lines


def read_tree(root: Path, keeps: Callable[[str], bool] | None = None) -> TreeState:
    """The commit and what differs from it; with `keeps`, only of the paths it keeps, each file by name."""
    commit = git(root, "rev-parse", "HEAD").strip()
    each_file = [] if keeps is None else ["--untracked-files=all"]
    changes = [line for line in git(root, "status", "--porcelain", *each_file).splitlines()
               if keeps is None or any(map(keeps, status_paths(line)))]
    return TreeState(commit, tuple(changes))


def report_tree(root: Path, keeps: Callable[[str], bool] | None = None) -> TreeState:
    state = read_tree(root, keeps)
    print(f"commit: {state.commit}")
    print("tree: not clean" if state.changes else "tree: clean")
    for change in state.changes:
        print(f"  {change}")
    return state


def judge_tree(root: Path, opening: TreeState, keeps: Callable[[str], bool] | None = None) -> Verdict:
    """PASS only where a run opened on a clean tree and closes on it at the same commit, so that what it passed is that
    commit. No check failed otherwise, so the run is INCOMPLETE, and its last lines say why."""
    closing = report_tree(root, keeps)
    if opening.changes or closing.changes or opening.commit != closing.commit:
        print(f"tree: this run opened at {opening.commit} with {len(opening.changes)} changes, so it stands on no one "
              "clean commit")
        return Verdict.INCOMPLETE
    return Verdict.PASS
