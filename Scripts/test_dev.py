"""Tests for the one command, run as a caller runs it: python -m unittest test_dev (from this directory)."""

from __future__ import annotations

import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import lint
import toolchains
from toolchains import REPOSITORY


def copy_tools(root: Path) -> None:
    """A throwaway repository holding the tools, for runs that write files or that fail."""
    (root / "Scripts").mkdir(parents=True)
    for script in (REPOSITORY / "Scripts").glob("*.py"):
        shutil.copy(script, root / "Scripts" / script.name)
    for name in (lint.FORMAT_CONFIG, lint.TIDY_CONFIG):
        shutil.copy(REPOSITORY / name, root / name)
    (root / ".gitignore").write_bytes(b"/build/\n__pycache__/\n")
    toolchains.git(root, "init", "-q")


def dev(*arguments: str, root: Path = REPOSITORY) -> tuple[int, list[str]]:
    done = subprocess.run([sys.executable, "-B", str(root / "Scripts" / "dev.py"), *arguments], cwd=root,
                          capture_output=True, text=True, check=False)
    return done.returncode, done.stdout.splitlines()


class VerdictTest(unittest.TestCase):
    def test_what_is_refused_is_incomplete_and_named(self):
        cases = ((("gate",), "gate: INCOMPLETE", "no operation named gate"),
                 ((), "dev: INCOMPLETE", "no operation named dev"),
                 (("lint", "--fix"), "lint: INCOMPLETE", "lint does not take --fix"),
                 (("check", "solver"), "check: INCOMPLETE", "check does not take solver"),
                 (("format", "Scripts/dev.py"), "format: INCOMPLETE", "no covered C++ file at: Scripts/dev.py"))
        for arguments, last, reason in cases:
            with self.subTest(arguments=arguments):
                code, lines = dev(*arguments)
                self.assertEqual((code, lines[-1]), (2, last))
                self.assertIn(f"refused: {reason}", lines)

    def test_check_reports_the_commit_the_tree_and_the_waivers(self):
        code, lines = dev("check")
        self.assertEqual(lines[-1], {0: "check: PASS", 1: "check: FAIL"}[code])
        self.assertTrue([line for line in lines if line.startswith("commit: ")])
        self.assertTrue([line for line in lines if line in ("tree: clean", "tree: not clean")])
        self.assertTrue([line for line in lines if line.startswith(("waivers: none", "waiver: "))])


class WritingAndFailingTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        copy_tools(self.root)
        self.source = self.root / "solver" / "src" / "a.cpp"
        self.source.parent.mkdir(parents=True)

    def tearDown(self):
        self.tmp.cleanup()

    def test_format_rewrites_the_named_file(self):
        self.source.write_bytes(b"int  f();\n")
        code, lines = dev("format", "solver/src/a.cpp", root=self.root)
        self.assertEqual((code, lines[-2:]), (0, ["formatted solver/src/a.cpp", "format: PASS"]))
        self.assertEqual(self.source.read_bytes(), b"int f();\n")

    def test_a_finding_fails_lint_and_changes_no_file(self):
        self.source.write_bytes(b"long  f();\n")
        code, lines = dev("lint", root=self.root)
        self.assertEqual((code, lines[-1], lines[-2]), (1, "lint: FAIL", "findings: 2"))
        self.assertTrue([line for line in lines if line.startswith("solver/src/a.cpp:1: google-runtime-int: ")])
        self.assertTrue([line for line in lines if line.startswith("solver/src/a.cpp:1: format: ")])
        self.assertEqual(self.source.read_bytes(), b"long  f();\n")

    def test_check_says_that_the_tree_is_not_clean(self):
        toolchains.git(self.root, "-c", "user.name=t", "-c", "user.email=t@localhost", "commit", "-q",
                       "--allow-empty", "-m", "seed")
        self.source.write_bytes(b"int f();\n")
        code, lines = dev("check", root=self.root)
        self.assertEqual((code, lines[-1]), (0, "check: PASS"))
        self.assertIn("tree: not clean", lines)


if __name__ == "__main__":
    unittest.main()
