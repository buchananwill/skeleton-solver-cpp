"""Tests of what the tree's own preset and test files say, with CMake run on the suite runner: no C++ is built here.
`python Scripts/dev.py tooling` runs them.
"""

from __future__ import annotations

import json
import re
import sys
import time
import unittest
from pathlib import Path

import builds
import cmake_cache
import gate_checks
import lint_files
import programs
import toolchains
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


def cache_variables(presets: dict[str, dict], name: str) -> dict[str, str]:
    """A preset's cache variables as CMake merges them: its own over what it inherits, an earlier parent over a later."""
    preset = presets[name]
    merged: dict[str, str] = {}
    inherits = preset.get("inherits", [])
    for parent in reversed([inherits] if isinstance(inherits, str) else inherits):
        merged |= cache_variables(presets, parent)
    for variable, value in preset.get("cacheVariables", {}).items():
        merged[variable] = value["value"] if isinstance(value, dict) else value
    return merged


class ReconfigureTest(ScratchDirectory):
    def test_what_a_reconfigure_writes_over_the_cache_passes_the_reach_check(self):
        """CMake writes each of a preset's cache variables into an existing cache as it is written, as `-D` does."""
        document = json.loads((REPOSITORY / "CMakePresets.json").read_text(encoding="utf-8"))
        presets = {preset["name"]: preset for preset in document["configurePresets"]}
        toolchain = resolved_toolchain()
        for name in builds.PRESETS:
            with self.subTest(preset=name):
                session = builds.Session(name, toolchain)
                given = toolchain.environment | builds.cmake_variables(session)
                variables = cache_variables(presets, name)
                lines = "".join(f"{variable}:UNINITIALIZED={value}\n" for variable, value in variables.items())
                written = re.sub(r"\$env\{(\w+)\}", lambda found: given[found[1]], lines)
                tools = cmake_cache.cached_tools(self.write("CMakeCache.txt", written))
                self.assertIn("CMAKE_CXX_COMPILER", [tool.name for tool in tools])
                compiler = {tool.name: tool.value for tool in tools}["CMAKE_CXX_COMPILER"]
                if builds.is_clang(session):
                    self.assertEqual(compiler, builds.expected_compiler(session))
                for tool in tools:
                    builds.require_cached_path(session, tool.name, tool.value)
                    if not builds.is_linux(session):
                        self.assertTrue(Path(tool.value).is_file(), tool.value)


class ClangPresetTest(unittest.TestCase):
    def test_the_eight_clang_presets_take_the_hosts_pinned_root_and_no_other_llvm_is_named(self):
        document = json.loads((REPOSITORY / "CMakePresets.json").read_text(encoding="utf-8"))
        presets = {preset["name"]: preset for preset in document["configurePresets"]}
        variable = f"$env{{{toolchains.LLVM_VARIABLE}}}"
        self.assertLessEqual({"windows_llvm", "linux_llvm"}, set(presets))
        self.assertFalse({"vs_clang", "clang"} & set(presets))
        for name in builds.PRESETS:
            with self.subTest(preset=name):
                compiler = cache_variables(presets, name)["CMAKE_CXX_COMPILER"]
                self.assertNotRegex(compiler, r"Tools/Llvm|/usr/bin/clang|Program Files/LLVM")
                if builds.is_clang(builds.Session(name, None)):
                    suffix = "/bin/clang++" + (".exe" if name.startswith("windows_") else "")
                    self.assertEqual(compiler, variable + suffix)


class SanitizerRuntimeTest(unittest.TestCase):
    DEPLOY = "skeleton_solver_deploy_sanitizer_runtime"

    def test_every_executable_target_deploys_the_sanitizer_runtime_for_itself(self):
        """A later executable that skips the call would fail to start in the sanitised Windows clang build."""
        listed = lint_files.listed_files(REPOSITORY)
        for relative in gate_checks.cmake_files(listed):
            commands = gate_checks.cmake_commands(lint_files.read_source(REPOSITORY / relative))
            executables = sorted(each.arguments[0].text for each in commands if each.name == "add_executable")
            deployed = sorted(each.arguments[0].text for each in commands if each.name == self.DEPLOY)
            with self.subTest(relative=relative):
                self.assertEqual(deployed, executables)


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
