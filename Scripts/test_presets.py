"""Tests of what the tree's own preset and test files say, with CMake run on the suite runner: no C++ is built here.
`python Scripts/dev.py tooling` runs them.
"""

from __future__ import annotations

import json
import re
import sys
import time
import unittest

import builds
import programs
from test_support import ScratchDirectory, resolved_toolchain
from toolchains import REPOSITORY

TESTS = REPOSITORY / "tests"
# A program that reports a passing test and then never ends, so that only the limit keeps its report from publication.
HANGING_PROGRAM = """import pathlib, time
report = '<testsuites><testsuite><testcase name="one" result="completed"/></testsuite></testsuites>'
pathlib.Path(__file__).with_name("report.xml.pending").write_text(report)
time.sleep(60)
"""


class ArmPresetTest(unittest.TestCase):
    def test_the_arm64_preset_names_the_emulator_that_runs_what_it_builds(self):
        presets = json.loads((REPOSITORY / "CMakePresets.json").read_text(encoding="utf-8"))["configurePresets"]
        (arm64,) = [preset for preset in presets if preset["name"] == "arm64"]
        emulator = arm64["cacheVariables"]["CMAKE_CROSSCOMPILING_EMULATOR"]
        self.assertEqual(emulator.split(";"), list(builds.ARM_EMULATOR))


class SuiteRunnerTest(ScratchDirectory):
    def test_a_program_that_runs_past_the_limit_is_stopped_and_publishes_no_report(self):
        cmake = resolved_toolchain().installation / builds.CMAKE_BIN / "cmake.exe"
        self.write("hang.py", HANGING_PROGRAM)
        report = self.root / "report.xml"
        command = [cmake, "-DEXECUTABLE=unused", "-DSUITE=skeleton.suite", f"-DREPORT={report.as_posix()}",
                   f"-DEMULATOR={sys.executable}|{(self.root / 'hang.py').as_posix()}", "-DSUITE_SECONDS=5",
                   "-P", TESTS / "run_suite.cmake"]
        started = time.perf_counter()
        done = programs.run(command, programs.bare_environment(), seconds=120)
        self.assertLess(time.perf_counter() - started, 50)
        self.assertNotEqual(done.returncode, 0)
        self.assertIn("report published: FALSE", " ".join(programs.text_of(done.stderr).split()))
        self.assertEqual(sorted(path.name for path in self.root.iterdir()), ["hang.py"])

    def test_the_runner_s_limit_is_under_the_one_ctest_holds_it_to(self):
        lists = (TESTS / "CMakeLists.txt").read_text(encoding="utf-8")
        limits = {name: int(seconds) for name, seconds in re.findall(r"set\((suite_\w+_seconds) (\d+)\)", lists)}
        self.assertLess(limits["suite_program_seconds"], limits["suite_ctest_seconds"])
        self.assertIn('"-DSUITE_SECONDS=${suite_program_seconds}"', lists)
        self.assertIn("PROPERTIES TIMEOUT ${suite_ctest_seconds})", lists)


if __name__ == "__main__":
    unittest.main()
