"""What the tooling tests share. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import functools
import shutil
import tempfile
import time
import unittest
from collections.abc import Callable, Sequence
from pathlib import Path
from unittest import mock

import lint_proof
import programs
import toolchains
from toolchains import REPOSITORY

PROBE_SECONDS = 3.0  # a linear scan of a probe takes a fraction of one; a quadratic one takes many
resolved_toolchain = functools.cache(toolchains.resolve)


def assert_scanned_in_linear_time(test: unittest.TestCase, probes: Sequence[str],
                                  scan: Callable[[str], object]) -> None:
    """Each hostile probe is scanned within `PROBE_SECONDS`, whatever its shape."""
    for probe in probes:
        with test.subTest(probe=probe[:40], size=len(probe)):
            started = time.perf_counter()
            scan(probe)
            test.assertLess(time.perf_counter() - started, PROBE_SECONDS)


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
    """What the source checks read, copied from the real tree: they hold the tree to rules that it meets."""
    for name in ("CMakeLists.txt", "LICENSE", "tests/CMakeLists.txt"):
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(REPOSITORY / name, root / name)
    for name in ("solver", "tests/third_party"):
        shutil.copytree(REPOSITORY / name, root / name)


def copy_tools(root: Path) -> None:
    """A throwaway repository holding the tools, for runs that write files or that fail."""
    (root / "Scripts").mkdir(parents=True)
    for script in (REPOSITORY / "Scripts").glob("*.py"):
        shutil.copy(script, root / "Scripts" / script.name)
    # The real waivers name files of the real tree, and lint reports a waiver that matches no line as stale.
    waivers = (root / "Scripts" / "lint_waivers.py").read_text(encoding="utf-8")
    start = waivers.index("WAIVERS: tuple[Waiver, ...] = (")
    (root / "Scripts" / "lint_waivers.py").write_text(waivers[:start] + "WAIVERS: tuple[Waiver, ...] = ()\n",
                                                      encoding="utf-8")
    lint_proof.write(root, ".gitignore", "/build/\n__pycache__/\n")
    seed_repository(root)
    seed_source_inputs(root)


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
