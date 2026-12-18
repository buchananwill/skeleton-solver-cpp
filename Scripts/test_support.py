"""What the tooling tests share. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import functools
import shutil
import tempfile
import unittest
from pathlib import Path

import lint_proof
import toolchains
from toolchains import REPOSITORY

resolved_toolchain = functools.cache(toolchains.resolve)


def copy_tools(root: Path) -> None:
    """A throwaway repository holding the tools, for runs that write files or that fail."""
    (root / "Scripts").mkdir(parents=True)
    for script in (REPOSITORY / "Scripts").glob("*.py"):
        shutil.copy(script, root / "Scripts" / script.name)
    lint_proof.copy_configurations(REPOSITORY, root)
    lint_proof.write(root, ".gitignore", "/build/\n__pycache__/\n")
    toolchains.git(root, "init", "-q")


def commit_all(root: Path) -> None:
    toolchains.git(root, "add", "-A")
    toolchains.git(root, "-c", "user.name=t", "-c", "user.email=t@localhost", "commit", "-q", "--allow-empty", "-m",
                   "seed")


class ScratchRepository(unittest.TestCase):
    """An empty repository holding the configurations lint reads."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        lint_proof.copy_configurations(REPOSITORY, self.root)
        toolchains.git(self.root, "init", "-q")

    def tearDown(self):
        self.tmp.cleanup()

    def write(self, name: str, text: str) -> Path:
        return lint_proof.write(self.root, name, text)
