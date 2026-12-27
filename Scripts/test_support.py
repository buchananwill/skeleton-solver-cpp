"""What the tooling tests share. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import contextlib
import functools
import hashlib
import io
import os
import shutil
import tarfile
import tempfile
import time
import unittest
from collections.abc import Callable, Iterator, Mapping, Sequence
from pathlib import Path
from unittest import mock

import gate_checks
import host_toolchain
import hosts
import lint_proof
import programs
import toolchain_provisioned
from lint_targets import Scope, Targets
from lint_waivers import WAIVERS
from toolchains import REPOSITORY

GROWTH = 4  # how much larger the second probe of each shape is
# Between linear growth, `GROWTH`, and quadratic, its square: the two are midway as powers of `GROWTH`.
MOST_SLOWER = GROWTH ** 1.5
TIMING_FLOOR = 0.05  # seconds, below which a time is too small to take a ratio of
PROBE_SECONDS = 20.0  # and no larger probe takes longer than this
resolved_toolchain = functools.cache(host_toolchain.resolve)


def windows_only(reason: str) -> Callable:
    """Runs only on Windows, for the reason named (Linux workspace decision 24)."""
    return unittest.skipUnless(hosts.IS_WINDOWS, reason)


def posix_only(reason: str) -> Callable:
    return unittest.skipIf(hosts.IS_WINDOWS, reason)


def standard_targets() -> Targets:
    """What `lint` and `check` choose with: a fresh one, as each counts the files it chose for."""
    return Targets(resolved_toolchain(), Scope.ARCHITECTURE_BRANCHES)


def seconds_to_scan(scan: Callable[[str], object], probe: str) -> float:
    """The shorter of two runs, so that a pause of the machine's is not taken for the scan's."""
    times = []
    for attempt in range(2):
        # A scan that keeps its last result would answer the second run from memory.
        text = probe + "\n" * attempt
        started = time.perf_counter()
        scan(text)
        times.append(time.perf_counter() - started)
    return min(times)


def assert_scanned_in_linear_time(test: unittest.TestCase, probes_of: Callable[[int], Sequence[str]], size: int,
                                  scan: Callable[[str], object]) -> None:
    """Each hostile shape is scanned in time in proportion to its size: `probes_of` gives the shapes at a size, and
    `size` is the larger of the two that are timed."""
    for probe, larger in zip(probes_of(size // GROWTH), probes_of(size), strict=True):
        with test.subTest(probe=probe[:40], size=len(probe)):
            smaller_seconds = seconds_to_scan(scan, probe)
            larger_seconds = seconds_to_scan(scan, larger)
            test.assertLess(larger_seconds, MOST_SLOWER * max(smaller_seconds, TIMING_FLOOR))
            test.assertLess(larger_seconds, PROBE_SECONDS)


@contextlib.contextmanager
def junction(link: Path, target: Path) -> Iterator[Path]:
    """A directory junction at `link` that leads to `target`, removed on leaving."""
    made = programs.run([hosts.host_api.SYSTEM32 / "cmd.exe", "/d", "/c", "mklink", "/J", link, target],
                        programs.bare_environment())
    programs.require_succeeded("mklink", made)
    try:
        yield link
    finally:
        os.rmdir(link)


def report_xml(suite: str, body: str) -> str:
    """A report as the framework writes it: one suite holding the cases in `body`."""
    return f'<testsuites><testsuite name="{suite}">{body}</testsuite></testsuites>'


def accept_every_tool(test: unittest.TestCase) -> None:
    """Let `programs.require_tool` pass any path for the test, which has no real tool to name."""
    patch = mock.patch.object(programs, "require_tool", side_effect=lambda tool, _roots: tool)
    patch.start()
    test.addCleanup(patch.stop)


def seed_repository(root: Path) -> None:
    """A repository holding what lint reads of the tree it judges, and nothing else."""
    lint_proof.copy_lint_inputs(REPOSITORY, root)
    programs.git(root, "init", "-q")


def seed_source_inputs(root: Path) -> None:
    """What the source checks read, copied from the real tree, with the waivers of the files copied: for a test of
    `check` over a tree of `copy_tools` that meets them."""
    for name in gate_checks.SOURCE_INPUTS:
        source = REPOSITORY / name
        if source.is_dir():
            shutil.copytree(source, root / name)
        else:
            (root / name).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(source, root / name)
    # A copied file needs its waivers to pass, and a waiver of a file that was not copied would be stale.
    kept = [tuple(each) for each in WAIVERS if (root / each.path).is_file()]
    with (root / "Scripts" / "lint_waivers.py").open("a", encoding="utf-8") as waivers:
        waivers.write(f"WAIVERS = tuple(Waiver(*each) for each in {kept!r})\n")


def copy_tools(root: Path) -> None:
    """A throwaway repository holding the tools, for runs that write files or that fail."""
    (root / "Scripts").mkdir(parents=True)
    for script in (REPOSITORY / "Scripts").glob("*.py"):
        shutil.copy(script, root / "Scripts" / script.name)
    shutil.copy(toolchain_provisioned.LOCK, root / "Scripts" / toolchain_provisioned.LOCK.name)
    # The real waivers name files of the real tree, and lint reports a waiver that matches no line as stale.
    waivers = (root / "Scripts" / "lint_waivers.py").read_text(encoding="utf-8")
    start = waivers.index("DECLARED: tuple[Waiver, ...] = (")
    (root / "Scripts" / "lint_waivers.py").write_text(waivers[:start] + "WAIVERS: tuple[Waiver, ...] = ()\n",
                                                      encoding="utf-8")
    lint_proof.write(root, ".gitignore", "/build/\n__pycache__/\n")
    seed_repository(root)


def tree_answers(*reads: tuple[str, str]) -> Callable[..., str]:
    """What `programs.git` answers of a tree: each reading's commit and status in turn, the last for as long as it is
    read again, and no file that Git is told not to compare."""
    remaining = iter(reads)
    reading = reads[0]

    def answer(_root: Path, word: str, *_rest: str) -> str:
        nonlocal reading
        if word == "rev-parse":
            reading = next(remaining, reading)
            return reading[0]
        return reading[1] if word == "status" else ""

    return answer


def digest_of(data: bytes) -> str:
    """The SHA-256 a lock names `data` by."""
    return hashlib.sha256(data).hexdigest()


def write_tar(path: Path, members: Mapping[str, str], mode: str) -> Path:
    """An archive at `path` of each member's text, every member executable, written in `tarfile`'s `mode`."""
    with tarfile.open(path, mode) as archive:
        for member, text in members.items():
            info = tarfile.TarInfo(member)
            data = text.encode()
            info.size = len(data)
            info.mode = 0o755
            archive.addfile(info, io.BytesIO(data))
    return path


def commit_all(root: Path) -> None:
    programs.git(root, "add", "-A")
    programs.git(root, "-c", "user.name=t", "-c", "user.email=t@localhost", "commit", "-q", "--allow-empty", "-m",
                   "seed")


class ScratchDirectory(unittest.TestCase):
    """An empty directory for each test, removed after it."""

    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)

    def write(self, name: str, text: str) -> Path:
        return lint_proof.write(self.root, name, text)


class ScratchRepository(ScratchDirectory):
    """A scratch directory seeded as a repository."""

    def setUp(self):
        super().setUp()
        seed_repository(self.root)
