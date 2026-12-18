"""Tests for running a program, and Git. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import os
import sys
import time
import unittest
from pathlib import Path

import programs
from programs import GIT, SYSTEM32, Refusal
from test_support import ScratchDirectory
from toolchains import REPOSITORY


class BareEnvironmentTest(unittest.TestCase):
    def test_holds_only_the_named_variables(self):
        bare = programs.bare_environment()
        self.assertEqual(set(bare), {"SystemRoot", "windir", "SystemDrive", "ComSpec", "PATH", "ProgramFiles",
                                     "ProgramFiles(x86)", "ProgramW6432", "TEMP", "TMP", "PROCESSOR_ARCHITECTURE",
                                     "NUMBER_OF_PROCESSORS"})
        self.assertEqual(bare["PATH"], str(SYSTEM32))


class RunningTest(unittest.TestCase):
    def test_a_program_that_fails_is_refused_with_what_it_said(self):
        command = [SYSTEM32 / "cmd.exe", "/d", "/c", "echo broken>&2 & exit /b 3"]
        with self.assertRaisesRegex(Refusal, "the probe failed: broken"):
            programs.run_or_refuse("the probe", command, programs.bare_environment())

    def test_a_streamed_program_gives_its_exit_code(self):
        command = [sys.executable, "-B", "-c", "raise SystemExit(3)"]
        self.assertEqual(programs.stream(command, os.environ, REPOSITORY), 3)

    def test_a_program_that_runs_past_its_limit_is_stopped_with_what_it_started(self):
        grandchild = "import subprocess, sys; subprocess.Popen([sys.executable, '-c', 'import time; time.sleep(60)'])"
        command = [sys.executable, "-B", "-c", f"{grandchild}; import time; time.sleep(60)"]
        started = time.perf_counter()
        with self.assertRaisesRegex(programs.Timeout, "ran past 1 s and was stopped"):
            programs.run(command, os.environ, seconds=1)
        self.assertLess(time.perf_counter() - started, 30)

    def test_a_timeout_is_a_refusal_to_a_caller_that_does_not_know_it(self):
        self.assertTrue(issubclass(programs.Timeout, Refusal))

    def test_a_streamed_program_that_runs_past_its_limit_is_stopped(self):
        command = [sys.executable, "-B", "-c", "import time; time.sleep(60)"]
        started = time.perf_counter()
        with self.assertRaises(programs.Timeout):
            programs.stream(command, os.environ, REPOSITORY, seconds=1)
        self.assertLess(time.perf_counter() - started, 30)

    def test_a_refusal_is_one_line(self):
        self.assertEqual(programs.refusal_line(Refusal("no tool")), "refused: no tool")

    def test_results_come_back_in_the_items_order(self):
        self.assertEqual(programs.parallel_map(str, range(64)), [str(number) for number in range(64)])

    def test_git_joins_a_path_only_where_it_is_asked_for(self):
        environment = programs.with_git({"PATH": str(SYSTEM32)})
        self.assertEqual(environment["PATH"], f"{SYSTEM32};{GIT.parent}")


class ReachTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        (self.root / "root").mkdir()
        (self.root / "rootless").mkdir()

    def test_a_root_holds_itself_and_what_is_under_it(self):
        root = self.root / "root"
        self.assertTrue(programs.is_inside(root, [root]))
        self.assertTrue(programs.is_inside(str(root).upper() + "\\deeper\\file", [root]))
        self.assertFalse(programs.is_inside(self.root / "rootless", [root]))
        self.assertFalse(programs.is_inside(root / ".." / "rootless", [root]))

    def test_a_junction_is_followed(self):
        root = self.root / "root"
        link = root / "link"
        command = [SYSTEM32 / "cmd.exe", "/d", "/c", "mklink", "/J", link, self.root / "rootless"]
        done = programs.run(command, programs.bare_environment())
        self.assertEqual(done.returncode, 0, done.stderr)
        try:
            self.assertFalse(programs.is_inside(link / "tool.exe", [root]))
        finally:
            os.rmdir(link)

    def test_a_tool_that_is_absent_or_outside_the_roots(self):
        with self.assertRaisesRegex(Refusal, "no such tool"):
            programs.require_tool(self.root / "clang.exe", [self.root])
        with self.assertRaisesRegex(Refusal, "outside the allowed roots"):
            programs.require_tool(GIT, [Path(self.root)])


if __name__ == "__main__":
    unittest.main()
