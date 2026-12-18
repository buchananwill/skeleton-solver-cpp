"""Tests for the presets' operations, against a fake program runner and a scratch repository: no C++ is built here.
`python Scripts/dev.py tooling` runs them.
"""

from __future__ import annotations

import contextlib
import io
import json
import re
import subprocess
import unittest
from collections.abc import Sequence
from pathlib import Path
from unittest import mock

import builds
import judging
import programs
import toolchains
from builds import PresetReport
from programs import Refusal
from test_support import ScratchDirectory, accept_every_tool, report_xml
from toolchains import Toolchain, Verdict

LOOP = "windows_clang_sanitised"
MANIFEST = "skeleton.suite.one\nskeleton.suite.two\nskeleton.other.three\nskeleton.suite.broken known_red Notes/ISSUE-broken.md\n"
LISTING = "skeleton.suite.\n  one\n  two\n  broken\nskeleton.other.\n  three\n"


def case_xml(name: str, failure: str | None = None) -> str:
    body = f'<failure message="{failure}"/>' if failure else ""
    return f'<testcase name="{name}" status="run" result="completed">{body}</testcase>'


def reports_of(*suites: tuple[str, str]) -> dict[str, str]:
    return {f"{suite}.xml": report_xml(suite, body) for suite, body in suites}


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
        self.realpath_code = 0
        self.reports = GREEN_REPORTS
        self.listing = LISTING
        self.smoke_code = 0
        self.list_code = 0
        self.refusal: Exception | None = None
        self.writes_cache = True
        self.build_type = "Debug" if "sanitised" in preset else "Release"
        self.extra_cache = ""
        self.links: dict[str, str] = {}

    def __call__(self, command: Sequence[object], environment: dict[str, str], **_keywords) -> subprocess.CompletedProcess:
        words = [str(word) for word in command]
        self.calls.append((words, dict(environment)))
        if self.refusal:
            raise self.refusal
        if "realpath" in words:
            resolved = "".join(f"{self.links.get(path, path)}\n" for path in words[words.index("--") + 1:])
            return done(self.realpath_code, resolved)
        if "--preset" in words:
            if self.writes_cache:
                self.write_cache()
            return done()
        if "--build" in words:
            return done(self.build_code, "compiling\n", "error: broken\n" if self.build_code else "")
        if words[0].endswith("ctest.exe") or "ctest" in words:
            (self.directory / judging.REPORT_DIRECTORY).mkdir(parents=True, exist_ok=True)
            for name, text in self.reports.items():
                (self.directory / judging.REPORT_DIRECTORY / name).write_text(text, encoding="utf-8")
            return done(1, "ctest output\n")
        if "--gtest_list_tests" in words:
            return done(self.list_code, self.listing, "list said no\n" if self.list_code else "")
        return done(self.smoke_code, "", "smoke said no\n" if self.smoke_code else "")

    def write_cache(self) -> None:
        self.directory.mkdir(parents=True, exist_ok=True)
        (self.directory / "CMakeCache.txt").write_text(
            f"CMAKE_BUILD_TYPE:STRING={self.build_type}\nCMAKE_CXX_COMPILER:FILEPATH={self.compiler}\n"
            f"CMAKE_LINKER:FILEPATH=CMAKE_LINKER-NOTFOUND\n{self.extra_cache}", encoding="utf-8")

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
        self.write("repo/Notes/ISSUE-broken.md", "skeleton.suite.broken\n")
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
        session = builds.Session(preset or self.preset, self.toolchain, filter_)
        return builds.perform(getattr(builds, goal), session)

    def configure_afresh(self) -> PresetReport:
        """Configure with no cache and no earlier call, so that no row of a table meets another's."""
        (self.fake.directory / "CMakeCache.txt").unlink(missing_ok=True)
        self.fake.calls.clear()
        return self.perform("configure")


class RosterTest(unittest.TestCase):
    def test_there_are_fifteen_presets_and_the_closing_three_are_among_them(self):
        self.assertEqual(len(builds.PRESETS), 15)
        self.assertEqual(len(set(builds.PRESETS)), 15)
        self.assertEqual(builds.CLOSING_PRESETS, ("windows_clang_sanitised", "windows_msvc", "linux_gcc_fma"))
        self.assertLessEqual(set(builds.CLOSING_PRESETS), set(builds.PRESETS))

    def test_an_unknown_preset_is_refused_with_the_roster(self):
        with self.assertRaisesRegex(Refusal, "no preset named windows_gcc; the presets are windows_msvc "):
            builds.require_preset("windows_gcc")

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

    def test_a_file_that_cannot_be_read_leaves_that_preset_incomplete_and_not_the_run(self):
        self.fake.refusal = PermissionError("denied")
        report = self.perform("configure")
        self.assertEqual((report.verdict, report.notes), (Verdict.INCOMPLETE, ("refused: denied",)))

    def test_a_stage_that_runs_past_its_limit_fails(self):
        self.fake.refusal = programs.Timeout("ran past 1800 s")
        report = self.perform("build")
        self.assertEqual((report.verdict, report.notes), (Verdict.FAIL, ("ran past 1800 s",)))


class LinuxCommandsTest(BuildsTest):
    preset = "linux_gcc_fma"
    compiler_name = ""

    def setUp(self):
        super().setUp()
        self.fake.compiler = "/usr/bin/g++"
        accept_every_tool(self)

    def test_a_linux_preset_runs_in_wsl_in_an_environment_of_three_variables(self):
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        words, environment = self.fake.calls[0]
        self.assertEqual(words[:9], [str(builds.WSL), "-d", "Ubuntu", "--cd", builds.wsl_path(self.repository), "--exec",
                                     "timeout", str(builds.STAGE_SECONDS), "env"])
        self.assertEqual(words[9:], ["-i", *builds.LINUX_VARIABLES, "cmake", "--preset", self.preset])
        self.assertEqual(environment, programs.bare_environment())

    def test_a_cached_path_outside_usr_and_the_snapshot_is_refused(self):
        cases = (("/usr/bin/g++", Verdict.PASS), (f"{builds.wsl_path(self.repository)}/tool", Verdict.PASS),
                 ("/opt/gcc/bin/g++", Verdict.INCOMPLETE), ("/usr/../opt/g++", Verdict.INCOMPLETE),
                 ("/usrlocal/g++", Verdict.INCOMPLETE), ("g++", Verdict.INCOMPLETE))
        for compiler, expected in cases:
            with self.subTest(compiler=compiler):
                self.fake.compiler = compiler
                report = self.configure_afresh()
                self.assertEqual(report.verdict, expected)
                self.assertEqual(len(self.fake.ran("--preset")), 1)
                if expected == Verdict.INCOMPLETE:
                    self.assertIn(f"CMAKE_CXX_COMPILER is {compiler}", report.notes[0])

    def test_a_cached_tool_that_links_out_of_the_roots_is_refused_and_a_link_inside_is_not(self):
        for link, expected in (("/opt/gcc/bin/g++", Verdict.INCOMPLETE), ("/usr/lib/gcc/g++-13", Verdict.PASS),
                               ("/mnt/c/elsewhere/g++", Verdict.INCOMPLETE)):
            with self.subTest(link=link):
                self.fake.links = {"/usr/bin/g++": link}
                report = self.configure_afresh()
                self.assertEqual(report.verdict, expected)
                self.assertEqual(len(self.fake.ran("--preset")), 1)
                if expected == Verdict.INCOMPLETE:
                    self.assertIn(link, report.notes[0])

    def test_a_link_is_followed_only_for_paths_already_inside_the_roots(self):
        self.fake.compiler = "/opt/gcc/bin/g++"
        self.assertEqual(self.perform("configure").verdict, Verdict.INCOMPLETE)
        self.assertEqual(self.fake.ran("realpath"), [])

    def test_wsl_failing_to_resolve_the_paths_leaves_the_preset_incomplete(self):
        self.fake.links = {}
        with mock.patch.object(builds, "resolved_in_wsl", side_effect=Refusal("WSL could not resolve")):
            self.assertEqual(self.perform("configure").verdict, Verdict.INCOMPLETE)

    def test_the_inner_timeout_and_the_outer_one_give_one_verdict(self):
        self.fake.build_code = 124
        self.assertEqual(self.perform("build").verdict, Verdict.FAIL)
        self.fake.refusal = programs.Timeout("ran past 1860 s")
        self.assertEqual(self.perform("build").verdict, Verdict.FAIL)

    def test_the_inner_timeout_fails_while_wsl_resolves_the_cached_paths(self):
        self.fake.realpath_code = 124
        report = self.perform("configure")
        self.assertEqual(report.verdict, Verdict.FAIL)
        self.assertTrue(report.notes[0].startswith(f"ran past {builds.STAGE_SECONDS} s"), report.notes)

    def test_what_wsl_could_not_run_is_incomplete_and_what_ran_and_failed_fails(self):
        cases = ((4294967295, Verdict.INCOMPLETE), (125, Verdict.INCOMPLETE), (126, Verdict.INCOMPLETE),
                 (127, Verdict.INCOMPLETE), (1, Verdict.FAIL), (128, Verdict.FAIL), (255, Verdict.FAIL))
        for code, expected in cases:
            with self.subTest(code=code):
                self.fake.build_code = code
                self.assertEqual(self.perform("build").verdict, expected)

    def test_a_linux_test_passes_the_filter_to_ctest_through_the_clean_environment(self):
        for target in (builds.TESTS_TARGET, builds.SMOKE_TARGET):
            self.write(f"repo/build/{self.preset}/tests/{target}", "")
        self.fake.reports = reports_of(("skeleton.other", case_xml("three")))
        report = self.perform("test", "skeleton.other")
        self.assertEqual((report.verdict, report.figure), (Verdict.PASS, "1 passed, red: none"))
        (ctest,) = self.fake.ran("ctest")
        start = ctest.index("env")
        self.assertEqual(ctest[start:start + 7], ["env", "-i", *builds.LINUX_VARIABLES,
                                                  f"{builds.FILTER_VARIABLE}=skeleton.other", "ctest"])

    def test_an_arm64_preset_runs_what_it_built_under_the_emulator(self):
        self.write("repo/build/linux_arm64_gcc/tests/skeleton_solver_tests", "")
        self.write("repo/build/linux_arm64_gcc/tests/skeleton_solver_smoke", "")
        session = builds.Session("linux_arm64_gcc", self.toolchain)
        builds.run_built(session, builds.find_target(session, builds.SMOKE_TARGET))
        words = self.fake.calls[0][0]
        start = words.index(builds.ARM_EMULATOR[0])
        self.assertEqual(words[start:], [*builds.ARM_EMULATOR, builds.wsl_path(builds.find_target(session, builds.SMOKE_TARGET))])

    def test_an_arm64_preset_configures_with_the_emulator_its_preset_names(self):
        text = (toolchains.REPOSITORY / "CMakePresets.json").read_text(encoding="utf-8")
        (arm64,) = [each for each in json.loads(text)["configurePresets"] if each["name"] == "arm64"]
        emulator = arm64["cacheVariables"]["CMAKE_CROSSCOMPILING_EMULATOR"]
        self.assertEqual(emulator.split(";"), list(builds.ARM_EMULATOR))
        self.fake.directory = self.repository / "build" / "linux_arm64_gcc"
        for value, expected in ((emulator, Verdict.PASS), ("qemu-aarch64;-L;/usr/x", Verdict.INCOMPLETE)):
            with self.subTest(value=value):
                self.fake.extra_cache = f"CMAKE_CROSSCOMPILING_EMULATOR:STRING={value}\n"
                (self.fake.directory / "CMakeCache.txt").unlink(missing_ok=True)
                self.assertEqual(self.perform("configure", preset="linux_arm64_gcc").verdict, expected)


class CacheTest(BuildsTest):
    def refused(self) -> bool:
        report = self.perform("configure")
        return report.verdict == Verdict.INCOMPLETE and bool(
            re.search("outside the allowed roots, not opened|relative path in the cache", report.notes[0]))

    def assert_refused_after_configure(self, named: str) -> None:
        report = self.configure_afresh()
        self.assertEqual(report.verdict, Verdict.INCOMPLETE)
        self.assertRegex(report.notes[0], "outside the allowed roots, not opened|relative path in the cache")
        self.assertIn(named, report.notes[0])
        self.assertEqual(len(self.fake.ran("--preset")), 1)

    def test_a_compiler_outside_the_roots_is_refused_after_configure(self):
        for compiler in ("C:/Program Files/LLVM/bin/clang++.exe", "cl.exe"):
            with self.subTest(compiler=compiler):
                self.fake.compiler = compiler
                self.assert_refused_after_configure(f"CMAKE_CXX_COMPILER is {compiler}" if compiler == "cl.exe"
                                                    else compiler)

    def test_a_stale_cache_is_refused_before_configure_runs(self):
        self.fake.compiler = "C:/Program Files/LLVM/bin/clang++.exe"
        self.fake.write_cache()
        self.assertTrue(self.refused())
        self.assertEqual(self.fake.calls, [])

    def test_every_tool_the_cache_names_is_held_to_the_roots(self):
        outside = "C:/Program Files/LLVM/bin/tool.exe"
        for entry in (f"CMAKE_C_COMPILER:FILEPATH={outside}", "CMAKE_CXX_COMPILER_LAUNCHER:STRING=ccache",
                      f"CMAKE_CXX_CLANG_TIDY:STRING={outside};-checks=*", "CMAKE_C_CLANG_TIDY:STRING=clang-tidy",
                      f"CMAKE_CROSSCOMPILING_EMULATOR:FILEPATH={outside}", f"CMAKE_AR:FILEPATH={outside}",
                      f"CMAKE_MAKE_PROGRAM:FILEPATH={outside}", f"CMAKE_CXX_COMPILER_AR:FILEPATH={outside}",
                      f"CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS:FILEPATH={outside}",
                      "CMAKE_TAPI:FILEPATH=tapi", "CMAKE_RANLIB:INTERNAL=ranlib", "CMAKE_RANLIB:INTERNAL=:ranlib"):
            with self.subTest(entry=entry):
                self.fake.extra_cache = entry + "\n"
                value = entry.split("=", 1)[1].split(";")[0]
                self.assert_refused_after_configure(value)

    def test_cmake_s_placeholder_names_no_tool(self):
        for entry in ("CMAKE_RANLIB:INTERNAL=:", "CMAKE_RANLIB:FILEPATH=:", "CMAKE_TAPI:FILEPATH=CMAKE_TAPI-NOTFOUND"):
            with self.subTest(entry=entry):
                self.fake.extra_cache = entry + "\n"
                self.assertEqual(self.configure_afresh().verdict, Verdict.PASS)

    def test_only_the_program_of_a_listed_value_is_a_path_and_a_flag_is_no_tool(self):
        inside = self.visual_studio / "tidy.exe"
        self.fake.extra_cache = (f"CMAKE_CXX_CLANG_TIDY:STRING={inside};-checks=C:/Program Files/LLVM\n"
                                 "CMAKE_CXX_FLAGS:STRING=cl.exe\nCMAKE_CXX_CLANG_TIDY_EXPORT_FIXES_DIR:PATH=rel\n")
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)

    def test_a_preset_configured_as_another_build_type_fails(self):
        for preset, wrong in ((LOOP, "Release"), ("windows_msvc", "Debug")):
            with self.subTest(preset=preset):
                self.write(f"repo/build/{preset}/placeholder", "")
                self.fake.directory = self.repository / "build" / preset
                self.fake.build_type = wrong
                report = self.perform("configure", preset=preset)
                self.assertEqual(report.verdict, Verdict.FAIL)
                self.assertIn(f"{preset} is configured as {wrong}, and its build type is", report.notes[0])

    def test_the_two_sanitised_presets_are_debug_and_the_others_release(self):
        for preset in builds.PRESETS:
            with self.subTest(preset=preset):
                self.assertEqual(builds.expected_build_type(builds.Session(preset, self.toolchain)),
                                 "Debug" if preset.endswith("_clang_sanitised") else "Release")

    def test_a_cache_that_was_not_written_fails(self):
        self.fake.writes_cache = False
        report = self.perform("configure")
        self.assertEqual(report.verdict, Verdict.FAIL)
        self.assertTrue(report.notes[0].startswith("configure left no"))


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

    def test_ctest_the_test_list_and_the_smoke_run_in_the_bare_environment(self):
        self.assertEqual(self.perform("test").verdict, Verdict.PASS)
        bare = programs.bare_environment()
        self.assertNotEqual(self.fake.calls[0][1], bare)
        self.assertEqual([environment for _, environment in self.fake.calls[2:]], [bare, bare, bare])

    def test_a_filter_runs_and_judges_only_what_it_selects_and_runs_no_smoke(self):
        self.fake.reports = reports_of(("skeleton.other", case_xml("three")))
        report = self.perform("test", "skeleton.other")
        self.assertEqual((report.verdict, report.figure), (Verdict.PASS, "1 passed, red: none"))
        (ctest,) = [call for call in self.fake.calls if call[0][0].endswith("ctest.exe")]
        self.assertEqual(ctest[0][ctest[0].index("-R") + 1], r"^(skeleton\.other)$")
        self.assertEqual(ctest[1][builds.FILTER_VARIABLE], "skeleton.other")
        self.assertEqual(len(self.fake.calls), 4)  # configure, build, ctest, list

    def test_an_old_report_is_deleted_before_the_run_so_it_cannot_stand_in_for_a_new_one(self):
        self.write(f"repo/build/{LOOP}/{judging.REPORT_DIRECTORY}/stale.xml", GREEN_REPORTS["skeleton.other.xml"])
        self.fake.reports = {}
        report = self.perform("test")
        self.assertEqual(report.verdict, Verdict.FAIL)
        self.assertIn("no report: skeleton.other.three", report.notes)
        self.assertFalse((self.fake.directory / judging.REPORT_DIRECTORY / "stale.xml").exists())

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

    def test_a_test_list_that_fails_to_run_fails_the_preset(self):
        self.fake.list_code = 5
        report = self.perform("test")
        self.assertEqual(report.verdict, Verdict.FAIL)
        self.assertEqual(report.notes[0], "the test list failed with exit code 5")
        self.assertIn("list said no", report.notes)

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


class SuiteTimeoutTest(unittest.TestCase):
    def test_a_suite_s_program_is_stopped_before_ctest_stops_the_script_that_runs_it(self):
        tests = toolchains.REPOSITORY / "tests"
        script = (tests / "run_suite.cmake").read_text(encoding="utf-8")
        lists = (tests / "CMakeLists.txt").read_text(encoding="utf-8")
        inner = int(re.search(r"^set\(suite_seconds (\d+)\)", script, re.MULTILINE)[1])
        outer = int(re.search(r"PROPERTIES TIMEOUT (\d+)", lists)[1])
        self.assertRegex(script, r"execute_process\([^)]*TIMEOUT \$\{suite_seconds\}\)")
        self.assertLess(inner, outer)


class OperationTest(unittest.TestCase):
    def run_goal(self, reports: dict[str, PresetReport], presets: Sequence[str]) -> tuple[Verdict, list[str]]:
        def stage(_goal: builds.Goal, session: builds.Session) -> PresetReport:
            print(f"starting {session.preset}")
            return reports[session.preset]

        output = io.StringIO()
        with mock.patch.object(builds, "perform", stage), contextlib.redirect_stdout(output):
            verdict = builds.run_goal(builds.test, presets, mock.sentinel.toolchain)
        return verdict, output.getvalue().splitlines()

    def test_each_preset_runs_and_prints_in_turn_in_the_declared_order_and_the_worst_verdict_is_returned(self):
        reports = {"windows_msvc": PresetReport("windows_msvc", Verdict.PASS, "4 passed, red: none", ()),
                   "linux_gcc": PresetReport("linux_gcc", Verdict.FAIL, "", ("one", "two")),
                   "linux_clang": PresetReport("linux_clang", Verdict.INCOMPLETE, "", ("refused: no wsl",))}
        verdict, lines = self.run_goal(reports, ["windows_msvc", "linux_gcc", "linux_clang"])
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertEqual(lines, ["starting windows_msvc", "windows_msvc: PASS 4 passed, red: none",
                                 "starting linux_gcc", "  one", "  two", "linux_gcc: FAIL",
                                 "starting linux_clang", "  refused: no wsl", "linux_clang: INCOMPLETE"])

    def test_an_unforeseen_error_leaves_its_preset_incomplete_and_the_run_goes_on(self):
        def goal(session: builds.Session) -> str:
            if session.preset == "windows_msvc":
                raise builds.BuildFailure(["broken"])
            if session.preset == "linux_gcc":
                raise KeyError("unforeseen")
            return "1 passed, red: none"

        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            verdict = builds.run_goal(goal, ["windows_msvc", "linux_gcc", "linux_clang"], mock.sentinel.toolchain)
        lines = output.getvalue().splitlines()
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertIn("  KeyError: 'unforeseen'", lines)
        self.assertEqual([line for line in lines if not line.startswith(" ")],
                         ["windows_msvc: FAIL", "linux_gcc: INCOMPLETE", "linux_clang: PASS 1 passed, red: none"])

    def test_an_unknown_preset_is_refused_before_any_runs(self):
        with mock.patch.object(builds, "perform") as perform, self.assertRaises(Refusal):
            builds.run_goal(builds.build, ["windows_msvc", "nope"], mock.sentinel.toolchain)
        perform.assert_not_called()


if __name__ == "__main__":
    unittest.main()
