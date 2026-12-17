"""Tests for the one command, run as a caller runs it: python -m unittest test_dev (from this directory)."""

from __future__ import annotations

import subprocess
import sys
import unittest

from toolchains import REPOSITORY


def dev(*arguments: str) -> tuple[int, list[str]]:
    done = subprocess.run([sys.executable, "-B", str(REPOSITORY / "Scripts" / "dev.py"), *arguments], cwd=REPOSITORY,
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


if __name__ == "__main__":
    unittest.main()
