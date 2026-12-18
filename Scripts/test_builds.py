"""Tests for the presets' operations, against a fake program runner and a scratch repository: no C++ is built here.
`python Scripts/dev.py tooling` runs them.
"""

from __future__ import annotations

import contextlib
import io
import subprocess
import time
import unittest
from collections.abc import Sequence
from pathlib import Path
from unittest import mock

import builds
import programs
from builds import PresetReport
from programs import Refusal
from test_support import ScratchDirectory
from toolchains import Toolchain, Verdict

LOOP = "windows_clang_sanitised"
MANIFEST = "skeleton.suite.one\nskeleton.suite.two\nskeleton.other.three\nskeleton.suite.broken known_red Notes/issue.md\n"
LISTING = "skeleton.suite.\n  one\n  two\n  broken\nskeleton.other.\n  three\n"


def case_xml(name: str, failure: str | None = None) -> str:
    body = f'<failure message="{failure}"/>' if failure else ""
    return f'<testcase name="{name}" status="run" result="completed">{body}</testcase>'


def reports_of(*suites: tuple[str, str]) -> dict[str, str]:
    return {f"{suite}.xml": f'<testsuites><testsuite name="{suite}">{body}</testsuite></testsuites>'
            for suite, body in suites}


GREEN_REPORTS = reports_of(("skeleton.suite", case_xml("one") + case_xml("two") + case_xml("broken", "red")),
                           ("skeleton.other", case_xml("three")))


def done(code: int = 0, out: str = "", err: str = "") -> subprocess.CompletedProcess[bytes]:
    return subprocess.CompletedProcess([], code, out.encode(), err.encode())


class FakePrograms:
    """Stands for `programs.run`: answers each command by what it is and writes what the real program would."""

    def __init__(self, repository: Path, preset: str, compiler: str):
        self.calls: list[tuple[list[str], dict[str, str]]] = []
        self.directory = repository / "build" / preset
        self.compiler = compiler
        self.build_code = 0
        self.reports = GREEN_REPORTS
        self.listing = LISTING
        self.smoke_code = 0
        self.refusal: Refusal | None = None

    def __call__(self, command: Sequence[object], environment: dict[str, str], **_keywords) -> subprocess.CompletedProcess:
        words = [str(word) for word in command]
        self.calls.append((words, dict(environment)))
        if self.refusal:
            raise self.refusal
        if "--preset" in words:
            self.directory.mkdir(parents=True, exist_ok=True)
            (self.directory / "CMakeCache.txt").write_text(
                f"CMAKE_BUILD_TYPE:STRING=Release\nCMAKE_CXX_COMPILER:FILEPATH={self.compiler}\n"
                "CMAKE_LINKER:FILEPATH=CMAKE_LINKER-NOTFOUND\n", encoding="utf-8")
            return done()
        if "--build" in words:
            return done(self.build_code, "compiling\n", "error: broken\n" if self.build_code else "")
        if words[0].endswith("ctest.exe") or "ctest" in words:
            (self.directory / builds.REPORT_DIRECTORY).mkdir(parents=True, exist_ok=True)
            for name, text in self.reports.items():
                (self.directory / builds.REPORT_DIRECTORY / name).write_text(text, encoding="utf-8")
            return done(1, "ctest output\n")
        if "--gtest_list_tests" in words:
            return done(0, self.listing)
        return done(self.smoke_code, "", "smoke said no\n" if self.smoke_code else "")

    def ran(self, *needles: str) -> list[list[str]]:
        return [words for words, _ in self.calls if all(needle in words for needle in needles)]


class BuildsTest(ScratchDirectory):
    preset = LOOP
    compiler_name = "VC/cl.exe"

    def setUp(self):
        super().setUp()
        self.visual_studio = self.root / "vs"
        cmake = self.visual_studio / builds.CMAKE_DIRECTORY / "CMake" / "bin"
        for name in ("cmake.exe", "ctest.exe"):
            self.write(str((cmake / name).relative_to(self.root)), "")
        self.repository = self.root / "repo"
        self.write("repo/tests/test_manifest.txt", MANIFEST)
        self.write("repo/Notes/issue.md", "skeleton.suite.broken\n")
        for target, where in ((builds.TESTS_TARGET, "tests"), (builds.SMOKE_TARGET, "tests/smoke")):
            self.write(f"repo/build/{self.preset}/{where}/{target}.exe", "")
        self.toolchain = Toolchain(environment={"PATH": "built", "INCLUDE": "built"}, installation=self.visual_studio,
                                   roots=(self.root,), clang=Path("c"), clang_format=Path("f"), clang_tidy=Path("t"),
                                   msvc_version="1", sdk_version="2")
        self.fake = FakePrograms(self.repository, self.preset, str(self.visual_studio / self.compiler_name))
        for patch in (mock.patch.object(builds, "REPOSITORY", self.repository),
                      mock.patch.object(programs, "run", self.fake)):
            patch.start()
            self.addCleanup(patch.stop)

    def perform(self, goal: str, filter_: str | None = None, preset: str | None = None) -> PresetReport:
        return builds.perform(goal, preset or self.preset, self.toolchain, filter_)


class RosterTest(unittest.TestCase):
    def test_there_are_fifteen_presets_and_the_closing_three_are_among_them(self):
        self.assertEqual(len(builds.PRESETS), 15)
        self.assertEqual(len(set(builds.PRESETS)), 15)
        self.assertEqual(builds.CLOSING_PRESETS, ("windows_clang_sanitised", "windows_msvc", "linux_gcc_fma"))
        self.assertLessEqual(set(builds.CLOSING_PRESETS), set(builds.PRESETS))
        self.assertEqual(builds.LOOP_PRESET, "windows_clang_sanitised")

    def test_an_unknown_preset_is_refused_with_the_roster(self):
        with self.assertRaisesRegex(Refusal, "no preset named windows_gcc; the presets are windows_msvc "):
            builds.require_preset("windows_gcc")

    def test_the_worst_verdict_is_fail_then_incomplete_then_pass(self):
        P, F, I = Verdict.PASS, Verdict.FAIL, Verdict.INCOMPLETE
        for verdicts, expected in (([P, P], P), ([P, I], I), ([I, F, P], F), ([F, I], F), ([], P)):
            with self.subTest(verdicts=verdicts):
                self.assertEqual(builds.worst(verdicts), expected)

    def test_a_windows_path_is_its_mount_in_wsl(self):
        self.assertEqual(builds.wsl_path(Path("D:/Coding/repo")), "/mnt/d/Coding/repo")


class CommandsTest(BuildsTest):
    def test_configure_runs_cmake_by_absolute_path_in_the_built_environment(self):
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        (words, environment), = self.fake.calls
        self.assertEqual(words, [str(self.visual_studio / builds.CMAKE_DIRECTORY / "CMake" / "bin" / "cmake.exe"),
                                 "--preset", LOOP])
        self.assertEqual(set(environment), {"PATH", "INCLUDE"})
        self.assertTrue(environment["PATH"].startswith(str(self.visual_studio / builds.CMAKE_DIRECTORY / "CMake")))
        self.assertIn(str(self.visual_studio / builds.CMAKE_DIRECTORY / "Ninja"), environment["PATH"])
        self.assertTrue(environment["PATH"].endswith(";built"))

    def test_build_configures_first_then_builds_the_presets_directory(self):
        self.assertEqual(self.perform("build").verdict, Verdict.PASS)
        self.assertEqual([words[1:] for words, _ in self.fake.calls], [["--preset", LOOP], ["--build", f"build/{LOOP}"]])

    def test_a_failed_build_fails_with_its_exit_code_and_what_it_said(self):
        self.fake.build_code = 1
        report = self.perform("build")
        self.assertEqual(report.verdict, Verdict.FAIL)
        self.assertEqual(report.notes[0], "build failed with exit code 1")
        self.assertIn("error: broken", report.notes)

    def test_a_program_that_cannot_run_leaves_the_preset_incomplete(self):
        self.fake.refusal = Refusal("could not run it")
        report = self.perform("configure")
        self.assertEqual((report.verdict, report.notes), (Verdict.INCOMPLETE, ("refused: could not run it",)))


class LinuxCommandsTest(BuildsTest):
    preset = "linux_gcc_fma"
    compiler_name = ""

    def setUp(self):
        super().setUp()
        self.fake.compiler = "/usr/bin/g++"
        patch = mock.patch.object(programs, "require_tool", side_effect=lambda tool, _roots: tool)
        patch.start()
        self.addCleanup(patch.stop)

    def test_a_linux_preset_runs_in_wsl_in_an_environment_of_three_variables(self):
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        (words, environment), = self.fake.calls
        self.assertEqual(words[:9], [str(builds.WSL), "-d", "Ubuntu", "--cd", builds.wsl_path(self.repository), "--exec",
                                     "timeout", "1800", "env"])
        self.assertEqual(words[9:], ["-i", *builds.LINUX_VARIABLES, "cmake", "--preset", self.preset])
        self.assertEqual(environment, programs.bare_environment())

    def test_a_cached_path_outside_usr_and_the_snapshot_is_refused(self):
        cases = (("/usr/bin/g++", Verdict.PASS), (f"{builds.wsl_path(self.repository)}/tool", Verdict.PASS),
                 ("/opt/gcc/bin/g++", Verdict.INCOMPLETE), ("/usr/../opt/g++", Verdict.INCOMPLETE),
                 ("/usrlocal/g++", Verdict.INCOMPLETE), ("g++", Verdict.INCOMPLETE))
        for compiler, expected in cases:
            with self.subTest(compiler=compiler):
                self.fake.compiler = compiler
                self.assertEqual(self.perform("configure").verdict, expected)

    def test_an_arm64_preset_runs_what_it_built_under_the_emulator(self):
        self.write("repo/build/linux_arm64_gcc/tests/skeleton_solver_tests", "")
        self.write("repo/build/linux_arm64_gcc/tests/skeleton_solver_smoke", "")
        session = builds.Session("linux_arm64_gcc", self.toolchain)
        session.built(session.find(builds.SMOKE_TARGET))
        words = self.fake.calls[0][0]
        self.assertEqual(words[words.index("env") + 5:words.index("env") + 9],
                         ["qemu-aarch64", "-L", "/usr/aarch64-linux-gnu", builds.wsl_path(session.find(builds.SMOKE_TARGET))])


class CacheTest(BuildsTest):
    def test_a_compiler_outside_the_roots_is_refused_before_use(self):
        for compiler in ("C:/Program Files/LLVM/bin/clang++.exe", "cl.exe"):
            with self.subTest(compiler=compiler):
                self.fake.compiler = compiler
                report = self.perform("configure")
                self.assertEqual(report.verdict, Verdict.INCOMPLETE)
                self.assertRegex(report.notes[0], "outside the allowed roots, not opened|relative path in the cache")

    def test_a_cache_that_was_not_written_fails(self):
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        (self.fake.directory / "CMakeCache.txt").unlink()
        with self.assertRaisesRegex(builds.BuildFailure, "configure left no"):
            builds.check_cache(builds.Session(self.preset, self.toolchain))


class TestGoalTest(BuildsTest):
    def test_an_unfiltered_run_holds_with_its_count_its_reds_and_the_smoke(self):
        report = self.perform("test")
        self.assertEqual((report.verdict, report.figure), (Verdict.PASS, "3 passed, red: skeleton.suite.broken"))
        self.assertEqual(len(self.fake.calls), 5)  # configure, build, ctest, list, smoke
        (ctest,) = self.fake.ran("--no-tests=error")
        self.assertEqual(ctest[ctest.index("-R") + 1], r"^(skeleton\.other|skeleton\.suite)$")
        for needed in ("--output-on-failure", "--test-output-truncation", "head"):
            self.assertIn(needed, ctest)
        self.assertNotIn(builds.FILTER_VARIABLE, self.fake.calls[2][1])

    def test_a_filter_runs_and_judges_only_what_it_selects_and_runs_no_smoke(self):
        self.fake.reports = reports_of(("skeleton.other", case_xml("three")))
        report = self.perform("test", "skeleton.other")
        self.assertEqual((report.verdict, report.figure), (Verdict.PASS, "1 passed, red: none"))
        (ctest,) = [call for call in self.fake.calls if call[0][0].endswith("ctest.exe")]
        self.assertEqual(ctest[0][ctest[0].index("-R") + 1], r"^(skeleton\.other)$")
        self.assertEqual(ctest[1][builds.FILTER_VARIABLE], "skeleton.other:skeleton.other.*")
        self.assertEqual(len(self.fake.calls), 4)  # configure, build, ctest, list

    def test_an_old_report_is_deleted_before_the_run_so_it_cannot_stand_in_for_a_new_one(self):
        self.write(f"repo/build/{LOOP}/{builds.REPORT_DIRECTORY}/stale.xml", GREEN_REPORTS["skeleton.other.xml"])
        self.fake.reports = {}
        report = self.perform("test")
        self.assertEqual(report.verdict, Verdict.FAIL)
        self.assertIn("no report: skeleton.other.three", report.notes)
        self.assertFalse((self.fake.directory / builds.REPORT_DIRECTORY / "stale.xml").exists())

    def test_each_way_a_run_can_fail_is_a_failure_that_says_so(self):
        broken = reports_of(("skeleton.suite", case_xml("one", "wrong") + case_xml("two") + case_xml("broken", "red")),
                            ("skeleton.other", case_xml("three")))
        cases = (("reports", broken, "skeleton.suite.one: failed: wrong"),
                 ("reports", {"skeleton.suite.xml": "<testsuites"}, "skeleton.suite.xml cannot be read"),
                 ("listing", LISTING + "  extra\n", "in the executable, not in the manifest: skeleton.other.extra"),
                 ("smoke_code", 3, "the smoke exited with 3"))
        for attribute, value, expected in cases:
            with self.subTest(expected=expected):
                self.fake.reports, self.fake.listing, self.fake.smoke_code = GREEN_REPORTS, LISTING, 0
                setattr(self.fake, attribute, value)
                report = self.perform("test")
                self.assertEqual(report.verdict, Verdict.FAIL)
                self.assertTrue([note for note in report.notes if note.startswith(expected)], report.notes)

    def test_a_filter_that_selects_nothing_fails_without_running_the_suites(self):
        report = self.perform("test", "skeleton.nothing")
        self.assertEqual((report.verdict, report.notes),
                         (Verdict.FAIL, ("the filter selects no test of the manifest: skeleton.nothing",)))
        self.assertEqual(self.fake.ran("--no-tests=error"), [])

    def test_a_filter_that_is_not_leading_components_is_refused(self):
        self.assertEqual(self.perform("test", "skeleton.a*").verdict, Verdict.INCOMPLETE)
        self.assertEqual(self.fake.calls, [])

    def test_a_missing_executable_fails(self):
        (self.repository / "build" / LOOP / "tests" / f"{builds.TESTS_TARGET}.exe").unlink()
        report = self.perform("test")
        self.assertEqual(report.verdict, Verdict.FAIL)
        self.assertTrue(report.notes[0].startswith("expected one skeleton_solver_tests.exe"))


class OperationTest(unittest.TestCase):
    def run_goal(self, reports: dict[str, PresetReport], presets: Sequence[str]) -> tuple[Verdict, list[str]]:
        def slowly(goal: str, preset: str, _toolchain: Toolchain, filter_: str | None) -> PresetReport:
            time.sleep(0.2 if preset == presets[0] else 0)
            return reports[preset]

        output = io.StringIO()
        with mock.patch.object(builds, "perform", slowly), contextlib.redirect_stdout(output):
            verdict = builds.run_goal("test", presets, mock.sentinel.toolchain)
        return verdict, output.getvalue().splitlines()

    def test_each_preset_prints_in_the_declared_order_and_the_worst_verdict_is_returned(self):
        reports = {"windows_msvc": PresetReport("windows_msvc", Verdict.PASS, "4 passed, red: none", ()),
                   "linux_gcc": PresetReport("linux_gcc", Verdict.FAIL, "", ("one", "two")),
                   "linux_clang": PresetReport("linux_clang", Verdict.INCOMPLETE, "", ("refused: no wsl",))}
        verdict, lines = self.run_goal(reports, ["windows_msvc", "linux_gcc", "linux_clang"])
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertEqual(lines, ["windows_msvc: PASS 4 passed, red: none", "  one", "  two", "linux_gcc: FAIL",
                                 "  refused: no wsl", "linux_clang: INCOMPLETE"])

    def test_an_unknown_preset_is_refused_before_any_runs(self):
        with mock.patch.object(builds, "perform") as perform, self.assertRaises(Refusal):
            builds.run_goal("build", ["windows_msvc", "nope"], mock.sentinel.toolchain)
        perform.assert_not_called()


if __name__ == "__main__":
    unittest.main()
