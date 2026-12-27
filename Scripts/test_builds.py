"""Tests for the presets' operations, against a fake program runner and a scratch repository: no C++ is built here.
`python Scripts/dev.py tooling` runs them.
"""

from __future__ import annotations

import contextlib
import io
import os
import shutil
import subprocess
import unittest
from collections.abc import Callable, Sequence
from pathlib import Path
from unittest import mock

import builds
import cmake_cache
import hosts
import judging
import lint_tidy
import lint
import pictures
import pin_checks
import programs
import sessions
import toolchains
from builds import PresetReport
from lint_files import Finding
from programs import Refusal
from test_pictures import CASES, FakeSvg
from test_support import ScratchDirectory, accept_every_tool, report_xml, windows_only
from toolchains import Toolchain
from verdicts import Verdict

LOOP = hosts.ROSTER.closing[0]
MANIFEST = "skeleton.suite.one\nskeleton.suite.two\nskeleton.other.three\nskeleton.suite.broken known_red Notes/ISSUE-broken.md\n"
LISTING = "skeleton.suite.\n  one\n  two\n  broken\nskeleton.other.\n  three\n"


def case_xml(name: str, failure: str | None = None) -> str:
    body = f'<failure message="{failure}"/>' if failure else ""
    return f'<testcase name="{name}" status="run" result="completed">{body}</testcase>'


def reports_of(*suites: tuple[str, str]) -> dict[str, str]:
    return {f"{suite}.xml": report_xml(suite, body) for suite, body in suites}


GREEN_REPORTS = reports_of(("skeleton.suite", case_xml("one") + case_xml("two") + case_xml("broken", "red")),
                           ("skeleton.other", case_xml("three")))
REFUSED = "outside the allowed roots, not opened|relative path in the cache"
PINNED_REFUSED = "inside another LLVM, not opened|is not the pinned compiler|no CMakeCXXCompiler.cmake"
COMPILER_ROOT = hosts.LINUX_SIDE.compiler_roots[0]
LINUX_REPORT = "\n".join([
    f"clang version {hosts.LINUX_SIDE.clang_version}",
    f"InstalledDir: {hosts.LINUX_SIDE.root}/bin",
    '#include "..." search starts here:',
    "#include <...> search starts here:",
    f" {COMPILER_ROOT}/include/c++/15",
    f" {hosts.LINUX_SIDE.root}/lib/clang/22/include",
    f" {COMPILER_ROOT}/include",
    "End of search list.",
    "",
])
RESOURCE_DIRECTORY = f"{hosts.LINUX_SIDE.root}/lib/clang/22"


def done(code: int = 0, out: str = "", err: str = "") -> subprocess.CompletedProcess[bytes]:
    return subprocess.CompletedProcess([], code, out.encode(), err.encode())


def captured(operation: Callable[[], Verdict]) -> tuple[Verdict, list[str]]:
    """The operation's verdict and the lines it printed."""
    output = io.StringIO()
    with contextlib.redirect_stdout(output):
        verdict = operation()
    return verdict, output.getvalue().splitlines()


class FakePrograms:
    """Stands for `programs.run`: answers each command by what it is and writes what the real program would."""

    def __init__(self, repository: Path, preset: str):
        self.calls: list[tuple[list[str], dict[str, str]]] = []
        self.directory = repository / "build" / preset
        self.compiler = ""  # what CMake caches and records: the test sets it once its toolchain is patched in
        self.recorded: str | None = None  # where it differs from the cache's, or None where it is the same
        self.writes_record = True
        self.records_a_compiler = True
        self.clang_report = LINUX_REPORT
        self.resource_directory = RESOURCE_DIRECTORY
        self.clang_version = f"clang version {hosts.LINUX_SIDE.clang_version}"
        self.version_code = 0
        self.resource_code = 0
        self.report_code = 0
        self.build_code = 0
        self.configure_code = 0
        self.configure_error = ""
        self.realpath_code = 0
        self.reports = GREEN_REPORTS
        self.listing = LISTING
        self.smoke_code = 0
        self.parity_code = 0
        self.parity_output = "parity 3 equal 3 excused 0\n"
        self.frame_code = 0
        self.frame_writes_image = True
        self.frame_images = (b"png", b"png")  # what the first and the second run write
        self.frame_runs = 0
        self.viewer_usage_code = builds.VIEWER_USAGE_EXIT
        self.viewer_unread_code = builds.VIEWER_UNREAD_EXIT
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
        if "realpath" in words or words[0].endswith("/realpath"):
            resolved = "".join(f"{self.links.get(path, path)}\n" for path in words[words.index("--") + 1:])
            return done(self.realpath_code, resolved)
        if "--version" in words:
            return done(self.version_code, self.clang_version + "\n")
        if "-print-resource-dir" in words:
            return done(self.resource_code, self.resource_directory + "\n", "it broke" if self.resource_code else "")
        if "-v" in words:
            return done(self.report_code, "", "it broke" if self.report_code else self.clang_report)
        if "--preset" in words:
            if self.writes_cache:
                self.write_cache()
            return done(self.configure_code, "", self.configure_error)
        if "--build" in words:
            return done(self.build_code, "compiling\n", "error: broken\n" if self.build_code else "")
        if words[0].endswith(("ctest.exe", "/ctest")) or "ctest" in words:
            (self.directory / judging.REPORT_DIRECTORY).mkdir(parents=True, exist_ok=True)
            for name, text in self.reports.items():
                (self.directory / judging.REPORT_DIRECTORY / name).write_text(text, encoding="utf-8")
            return done(1, "ctest output\n")
        if "--gtest_list_tests" in words:
            return done(self.list_code, self.listing, "list said no\n" if self.list_code else "")
        if words[0].endswith((builds.FRAME_TARGET, f"{builds.FRAME_TARGET}.exe")):
            if self.frame_writes_image:
                Path(words[-1]).write_bytes(self.frame_images[self.frame_runs])
            self.frame_runs += 1
            return done(self.frame_code, "frame check said so\n", "frame check said no\n" if self.frame_code else "")
        if words[0].endswith((builds.VIEWER_TARGET, f"{builds.VIEWER_TARGET}.exe")):
            return done(self.viewer_usage_code if "a" in words[1:] else self.viewer_unread_code, "",
                        "viewer said so\n")
        if words[-1].endswith((builds.PARITY_TARGET, f"{builds.PARITY_TARGET}.exe")):
            return done(self.parity_code, self.parity_output, "parity said no\n" if self.parity_code else "")
        return done(self.smoke_code, "", "smoke said no\n" if self.smoke_code else "")

    def write_cache(self) -> None:
        self.directory.mkdir(parents=True, exist_ok=True)
        (self.directory / "CMakeCache.txt").write_text(
            f"CMAKE_BUILD_TYPE:STRING={self.build_type}\nCMAKE_CXX_COMPILER:FILEPATH={self.compiler}\n"
            f"CMAKE_LINKER:FILEPATH=CMAKE_LINKER-NOTFOUND\n{self.extra_cache}", encoding="utf-8")
        if self.writes_record:
            record = self.directory / "CMakeFiles" / "3.31.6" / cmake_cache.COMPILER_RECORD
            record.parent.mkdir(parents=True, exist_ok=True)
            compiler = self.recorded if self.recorded is not None else self.compiler
            line = f'set(CMAKE_CXX_COMPILER "{compiler}")\n' if self.records_a_compiler else ""
            record.write_text(f'set(CMAKE_CXX_COMPILER_ID "Clang")\n{line}', encoding="utf-8")

    def ran(self, *needles: str) -> list[list[str]]:
        return [words for words, _ in self.calls if all(needle in words for needle in needles)]

    def stage_calls(self) -> list[tuple[list[str], dict[str, str]]]:
        """The stages, without what a host asks of its compiler and its paths on the way to them."""
        asked = ("--version", "-print-resource-dir", "-v", "--")
        return [call for call in self.calls if not any(word in call[0] for word in asked)]


def on_the_host(word: str) -> str:
    """`sessions.host_tool` for a test, which has no real tool to name."""
    return word if word.startswith("/") else f"/usr/bin/{word}"


class BuildsTest(ScratchDirectory):
    """Over each host's own presets: its programs stand for Visual Studio's tools on Windows and for `/usr`'s here."""

    preset = LOOP

    def setUp(self):
        super().setUp()
        self.visual_studio = self.root / "vs"
        cmake = self.visual_studio / builds.CMAKE_DIRECTORY / "CMake" / "bin"
        for name in ("cmake.exe", "ctest.exe"):
            self.write(str((cmake / name).relative_to(self.root)), "")
        self.repository = self.root / "repo"
        self.write("repo/tests/test_manifest.txt", MANIFEST)
        self.write("repo/Notes/ISSUE-broken.md", "skeleton.suite.broken\n")
        self.write_targets(self.preset)
        self.toolchain = Toolchain(environment={"PATH": "built", "INCLUDE": "built"}, installation=self.visual_studio,
                                   roots=(self.root,), clang=Path("c"), clang_format=Path("f"), clang_tidy=Path("t"),
                                   description="the test's")
        self.drawing = mock.Mock(return_value=[])
        self.fake = FakePrograms(self.repository, self.preset)
        for patch in (mock.patch.object(toolchains, "REPOSITORY", self.repository),
                      mock.patch.object(hosts.host_api, "WINDOWS_LLVM", self.root / "llvm", create=True),
                      mock.patch.object(sessions, "host_tool", on_the_host),
                      mock.patch.object(builds, "picture_problems", self.drawing),
                      mock.patch.object(programs, "run", self.fake)):
            patch.start()
            self.addCleanup(patch.stop)
        self.fake.compiler = self.compiler_of(self.preset)

    def compiler_of(self, preset: str) -> str:
        """What CMake writes for the preset when it is configured right."""
        session = sessions.Session(preset, self.toolchain)
        if sessions.is_clang(session):
            return (hosts.LINUX_SIDE.tool("clang++") if sessions.is_linux(session)
                    else hosts.host_api.windows_llvm_tool("clang++").as_posix())
        if sessions.is_linux(session):
            return hosts.LINUX_SIDE.gcc_tool("g++")
        return str(self.visual_studio / "VC" / "cl.exe")

    def perform(self, goal: str, filter_: str | None = None, preset: str | None = None) -> PresetReport:
        session = sessions.Session(preset or self.preset, self.toolchain, filter_)
        return builds.perform(getattr(builds, goal), session)

    def write_targets(self, preset: str) -> None:
        for target, where in ((builds.TESTS_TARGET, "tests"), (builds.SMOKE_TARGET, "tests/smoke"),
                              (builds.PARITY_TARGET, "tests")):
            self.write(f"repo/build/{preset}/{where}/{self.executable(target, preset)}", "")

    def executable(self, target: str, preset: str | None = None) -> str:
        return builds.executable_name(sessions.Session(preset or self.preset, None), target)

    def stale_cache(self, compiler: str, recorded: str | None = None, links: dict[str, str] | None = None,
                    records_a_compiler: bool = True) -> None:
        """An earlier configure's cache, over which the next one writes the pinned compiler."""
        self.fake.compiler, self.fake.recorded, self.fake.links = compiler, recorded, links or {}
        self.fake.records_a_compiler = records_a_compiler
        self.fake.write_cache()
        self.fake.compiler, self.fake.recorded = self.compiler_of(self.preset), None
        self.fake.records_a_compiler = True
        self.fake.calls.clear()

    def configure_with_hostile_llvm_variable(self, value: str) -> None:
        """A caller's value for the pinned root, in its environment and in the toolchain's, changes nothing."""
        hostile = {toolchains.LLVM_VARIABLE: value}
        self.toolchain = self.toolchain._replace(environment=self.toolchain.environment | hostile)
        with mock.patch.dict(os.environ, hostile):
            self.assertEqual(self.perform("configure").verdict, Verdict.PASS)

    def configure_afresh(self, preset: str | None = None) -> PresetReport:
        """Configure with no cache and no earlier call, so that no row of a table meets another's."""
        self.fake.directory = self.repository / "build" / (preset or self.preset)
        (self.fake.directory / "CMakeCache.txt").unlink(missing_ok=True)
        self.fake.calls.clear()
        return self.perform("configure", preset=preset)

    def assert_configured_once(self, report: PresetReport, expected: Verdict, named: str) -> None:
        """CMake configured once and the preset has the verdict; a refusal names what it refused."""
        self.assertEqual(report.verdict, expected)
        self.assertEqual(len(self.fake.ran("--preset")), 1)
        if expected == Verdict.INCOMPLETE:
            self.assertRegex(report.notes[0], REFUSED)
            self.assertIn(named, report.notes[0])


@windows_only("names Windows's presets and its pinned compilers; test_hosts holds this host's")
class RosterTest(unittest.TestCase):
    def test_there_are_fifteen_presets_and_the_closing_three_are_among_them(self):
        self.assertEqual(len(hosts.PRESETS), 15)
        self.assertEqual(len(set(hosts.PRESETS)), 15)
        self.assertEqual(hosts.ROSTER.closing, ("windows_clang_sanitised", "windows_msvc", "linux_gcc_fma"))
        self.assertLessEqual(set(hosts.ROSTER.closing), set(hosts.PRESETS))

    def test_the_viewer_preset_is_none_of_the_fifteen_so_no_other_operation_takes_it(self):
        self.assertEqual(hosts.ROSTER.viewer, "windows_viewer")
        self.assertNotIn(hosts.ROSTER.viewer, hosts.PRESETS)
        self.assertNotIn(hosts.ROSTER.viewer, hosts.ROSTER.closing)
        with self.assertRaisesRegex(Refusal, "no preset named windows_viewer"):
            builds.require_preset(hosts.ROSTER.viewer)

    def test_an_unknown_preset_is_refused_with_the_roster(self):
        with self.assertRaisesRegex(Refusal, "no preset named windows_gcc; the presets are windows_msvc "):
            builds.require_preset("windows_gcc")

    def test_a_windows_path_is_its_mount_in_wsl(self):
        self.assertEqual(hosts.host_api.linux_path(Path("D:/Coding/repo")), "/mnt/d/Coding/repo")

    def test_eight_presets_are_clang_and_each_has_its_hosts_pinned_compiler_while_the_others_have_none(self):
        windows = "C:/Toolchains/llvm-22.1.8/bin/clang++.exe"
        linux = "/usr/local/lib/llvm-22.1.8/bin/clang++"
        pinned = {"windows_clang": windows, "windows_clang_fma": windows, "windows_clang_sanitised": windows,
                  "windows_clang_exceptions_rtti": windows, "linux_clang": linux, "linux_clang_fma": linux,
                  "linux_clang_sanitised": linux, "linux_arm64_clang": linux}
        for preset in hosts.PRESETS:
            with self.subTest(preset=preset):
                session = sessions.Session(preset, mock.sentinel.toolchain)
                self.assertEqual(sessions.is_clang(session), preset in pinned)
                self.assertEqual(pin_checks.expected_compiler(session), pinned.get(preset))


class CommandsTest(BuildsTest):
    @windows_only("Visual Studio's CMake; test_sessions holds this host's")
    def test_configure_runs_cmake_by_absolute_path_in_the_built_environment(self):
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        (words, environment), = self.fake.calls
        self.assertEqual(words, [str(self.visual_studio / builds.CMAKE_DIRECTORY / "CMake" / "bin" / "cmake.exe"),
                                 "--preset", LOOP])
        self.assertEqual(set(environment), {"PATH", "INCLUDE", toolchains.LLVM_VARIABLE})
        self.assertEqual(environment[toolchains.LLVM_VARIABLE], (self.root / "llvm").as_posix())
        self.assertTrue(environment["PATH"].startswith(str(self.visual_studio / builds.CMAKE_DIRECTORY / "CMake")))
        self.assertIn(str(self.visual_studio / builds.CMAKE_DIRECTORY / "Ninja"), environment["PATH"])
        self.assertTrue(environment["PATH"].endswith(";built"))

    def test_build_configures_first_then_builds_the_presets_directory(self):
        self.assertEqual(self.perform("build").verdict, Verdict.PASS)
        self.assertEqual([words[1:] for words, _ in self.fake.stage_calls()],
                         [["--preset", LOOP], ["--build", f"build/{LOOP}"]])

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


@windows_only("the words WSL is given; test_sessions and test_pin_checks hold this host's")
class LinuxCommandsTest(BuildsTest):
    preset = "linux_gcc_fma"

    def setUp(self):
        super().setUp()
        self.fake.compiler = "/usr/bin/g++"
        accept_every_tool(self)

    def test_a_linux_preset_runs_in_wsl_in_an_environment_of_three_variables(self):
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        words, environment = self.fake.calls[0]
        repository = hosts.host_api.linux_path(self.repository)
        self.assertEqual(words[:9], [str(hosts.host_api.WSL), "-d", "Ubuntu", "--cd", repository,
                                     "--exec", "timeout", str(sessions.STAGE_SECONDS), "env"])
        root = f"{toolchains.LLVM_VARIABLE}={hosts.LINUX_SIDE.root}"
        gcc = f"{toolchains.GCC_VARIABLE}=/usr/bin"
        self.assertEqual(words[9:], ["-i", *sessions.LINUX_VARIABLES, root, gcc, "cmake", "--preset", self.preset])
        self.assertEqual(environment, programs.bare_environment())

    def test_a_caller_s_llvm_variable_changes_nothing_in_wsl(self):
        self.configure_with_hostile_llvm_variable("/hostile")
        words, environment = self.fake.calls[0]
        given = [word for word in words if word.startswith(f"{toolchains.LLVM_VARIABLE}=")]
        self.assertEqual(given, [f"{toolchains.LLVM_VARIABLE}={hosts.LINUX_SIDE.root}"])
        self.assertNotIn(toolchains.LLVM_VARIABLE, environment)

    def test_a_cached_path_outside_usr_and_the_snapshot_is_refused(self):
        cases = (("/usr/bin/g++", Verdict.PASS), (f"{hosts.host_api.linux_path(self.repository)}/tool", Verdict.PASS),
                 ("/opt/gcc/bin/g++", Verdict.INCOMPLETE), ("/usr/../opt/g++", Verdict.INCOMPLETE),
                 ("/usrlocal/g++", Verdict.INCOMPLETE), ("g++", Verdict.INCOMPLETE))
        for compiler, expected in cases:
            with self.subTest(compiler=compiler):
                self.fake.compiler = compiler
                self.assert_configured_once(self.configure_afresh(), expected, compiler)

    def test_a_cached_tool_that_links_out_of_the_roots_is_refused_and_a_link_inside_is_not(self):
        for link, expected in (("/opt/gcc/bin/g++", Verdict.INCOMPLETE), ("/usr/lib/gcc/g++-13", Verdict.PASS),
                               ("/mnt/c/elsewhere/g++", Verdict.INCOMPLETE)):
            with self.subTest(link=link):
                self.fake.links = {"/usr/bin/g++": link}
                self.assert_configured_once(self.configure_afresh(), expected, link)

    def test_a_link_is_followed_only_for_paths_already_inside_the_roots(self):
        self.fake.compiler = "/opt/gcc/bin/g++"
        self.assertEqual(self.perform("configure").verdict, Verdict.INCOMPLETE)
        self.assertEqual(self.fake.ran("realpath"), [])

    def test_wsl_failing_to_resolve_the_paths_leaves_the_preset_incomplete(self):
        self.fake.links = {}
        with mock.patch.object(pin_checks, "resolved_in_linux", side_effect=Refusal("WSL could not resolve")):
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
        self.assertTrue(report.notes[0].startswith(f"ran past {sessions.STAGE_SECONDS} s"), report.notes)

    def test_what_wsl_could_not_run_is_incomplete_and_what_ran_and_failed_fails(self):
        cases = ((4294967295, Verdict.INCOMPLETE), (125, Verdict.INCOMPLETE), (126, Verdict.INCOMPLETE),
                 (127, Verdict.INCOMPLETE), (1, Verdict.FAIL), (128, Verdict.FAIL), (255, Verdict.FAIL))
        for code, expected in cases:
            with self.subTest(code=code):
                self.fake.build_code = code
                self.assertEqual(self.perform("build").verdict, expected)

    def test_a_linux_test_passes_the_filter_to_ctest_through_the_clean_environment(self):
        self.write_targets(self.preset)
        self.fake.reports = reports_of(("skeleton.other", case_xml("three")))
        report = self.perform("test", "skeleton.other")
        self.assertEqual((report.verdict, report.figure), (Verdict.PASS, "1 passed, red: none"))
        (ctest,) = self.fake.ran("ctest")
        start = ctest.index("env")
        expected = ["env", "-i", *sessions.LINUX_VARIABLES, f"{builds.FILTER_VARIABLE}=skeleton.other", "ctest"]
        self.assertEqual(ctest[start:start + len(expected)], expected)

    def test_ctest_in_wsl_is_told_to_run_eight_suites_at_once_natively_and_emulated(self):
        for preset in (self.preset, "linux_arm64_gcc"):
            with self.subTest(preset=preset):
                self.fake.calls.clear()
                builds.run_suites(sessions.Session(preset, self.toolchain), ["skeleton.other"])
                (ctest,) = self.fake.ran("ctest")
                self.assertEqual(ctest[ctest.index("--parallel") + 1], "8")

    def test_an_arm64_preset_runs_what_it_built_under_the_emulator(self):
        self.write_targets("linux_arm64_gcc")
        session = sessions.Session("linux_arm64_gcc", self.toolchain)
        builds.run_built(session, builds.find_target(session, builds.build_directory(session), builds.SMOKE_TARGET))
        words = self.fake.calls[0][0]
        start = words.index(builds.ARM_EMULATOR[0])
        target = builds.find_target(session, builds.build_directory(session), builds.SMOKE_TARGET)
        smoke = hosts.host_api.linux_path(target)
        self.assertEqual(words[start:], [*builds.ARM_EMULATOR, smoke])

    def test_an_arm64_preset_configures_with_the_emulator_by_its_absolute_path_alone(self):
        for emulator, expected in ((";".join(builds.ARM_EMULATOR), Verdict.PASS),
                                   ("qemu-aarch64;-L;/usr/x", Verdict.INCOMPLETE)):
            with self.subTest(emulator=emulator):
                self.fake.extra_cache = f"CMAKE_CROSSCOMPILING_EMULATOR:STRING={emulator}\n"
                report = self.configure_afresh("linux_arm64_gcc")
                self.assert_configured_once(report, expected, emulator.split(";")[0])


class CacheTest(BuildsTest):
    def assert_refused_after_configure(self, named: str) -> None:
        self.assert_configured_once(self.configure_afresh(), Verdict.INCOMPLETE, named)

    def test_a_compiler_outside_the_roots_is_refused_after_configure(self):
        llvm = "C:/Program Files/LLVM/bin/clang++.exe"
        self.fake.compiler = llvm
        self.assert_refused_after_configure(llvm)

    def test_a_compiler_named_by_no_absolute_path_is_refused_after_configure(self):
        self.fake.compiler = "cl.exe"
        self.assert_refused_after_configure("cl.exe")

    @windows_only("how Windows names a relative path, which a Linux preset refuses as outside the roots")
    def test_a_relative_compiler_is_named_by_its_cache_entry(self):
        self.fake.compiler = "cl.exe"
        self.assert_refused_after_configure("CMAKE_CXX_COMPILER is cl.exe")

    def test_a_stale_cache_is_refused_before_configure_runs(self):
        self.fake.compiler = "C:/Program Files/LLVM/bin/clang++.exe"
        self.fake.write_cache()
        report = self.perform("configure")
        self.assertEqual(report.verdict, Verdict.INCOMPLETE)
        self.assertRegex(report.notes[0], REFUSED)
        self.assertEqual(self.fake.ran("--preset"), [])

    def test_every_tool_the_cache_names_is_held_to_the_roots(self):
        outside = "C:/Program Files/LLVM/bin/tool.exe"
        cases = ((f"CMAKE_C_COMPILER:FILEPATH={outside}", outside),
                 ("CMAKE_CXX_COMPILER_LAUNCHER:STRING=ccache", "ccache"),
                 (f"CMAKE_CXX_CLANG_TIDY:STRING={outside};-checks=*", outside),
                 ("CMAKE_C_CLANG_TIDY:STRING=clang-tidy", "clang-tidy"),
                 (f"CMAKE_CROSSCOMPILING_EMULATOR:FILEPATH={outside}", outside),
                 (f"CMAKE_AR:FILEPATH={outside}", outside), (f"CMAKE_MAKE_PROGRAM:FILEPATH={outside}", outside),
                 (f"CMAKE_CXX_COMPILER_AR:FILEPATH={outside}", outside),
                 (f"CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS:FILEPATH={outside}", outside),
                 ("CMAKE_TAPI:FILEPATH=tapi", "tapi"), ("CMAKE_RANLIB:INTERNAL=ranlib", "ranlib"),
                 ("CMAKE_RANLIB:INTERNAL=:ranlib", ":ranlib"))
        for entry, named in cases:
            with self.subTest(entry=entry):
                self.fake.extra_cache = entry + "\n"
                self.assert_refused_after_configure(named)

    def test_cmake_s_placeholder_names_no_tool(self):
        for entry in ("CMAKE_RANLIB:INTERNAL=:", "CMAKE_RANLIB:FILEPATH=:", "CMAKE_TAPI:FILEPATH=CMAKE_TAPI-NOTFOUND"):
            with self.subTest(entry=entry):
                self.fake.extra_cache = entry + "\n"
                self.assertEqual(self.configure_afresh().verdict, Verdict.PASS)

    def test_only_the_program_of_a_listed_value_is_a_path_and_a_flag_is_no_tool(self):
        inside = (self.repository / "tidy.exe").as_posix()
        self.fake.extra_cache = (f"CMAKE_CXX_CLANG_TIDY:STRING={inside};-checks=C:/Program Files/LLVM\n"
                                 "CMAKE_CXX_FLAGS:STRING=cl.exe\nCMAKE_CXX_CLANG_TIDY_EXPORT_FIXES_DIR:PATH=rel\n")
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)

    def test_a_preset_configured_as_another_build_type_fails(self):
        for preset, wrong in ((LOOP, "Release"), (hosts.ROSTER.reference, "Debug")):
            with self.subTest(preset=preset):
                self.write(f"repo/build/{preset}/placeholder", "")
                self.fake.directory = self.repository / "build" / preset
                self.fake.compiler = self.compiler_of(preset)
                self.fake.build_type = wrong
                report = self.perform("configure", preset=preset)
                self.assertEqual(report.verdict, Verdict.FAIL)
                self.assertIn(f"{preset} is configured as {wrong}, and its build type is", report.notes[0])

    def test_the_two_sanitised_presets_are_debug_and_the_others_release(self):
        for preset in hosts.PRESETS:
            with self.subTest(preset=preset):
                self.assertEqual(builds.expected_build_type(sessions.Session(preset, self.toolchain)),
                                 "Debug" if preset.endswith("_clang_sanitised") else "Release")

    def test_a_cache_that_was_not_written_fails(self):
        self.fake.writes_cache = False
        report = self.perform("configure")
        self.assertEqual(report.verdict, Verdict.FAIL)
        self.assertTrue(report.notes[0].startswith("configure left no"))


@windows_only("Windows's pinned compiler and Visual Studio's LLVM; test_pin_checks holds this host's")
class PinnedCompilerTest(BuildsTest):
    """A clang preset's compiler is the pinned one in the cache and in each record, or the preset is not configured."""

    def other_llvm(self) -> str:
        return (self.visual_studio / hosts.host_api.VISUAL_STUDIO_LLVM / "x64" / "bin" / "clang++.exe").as_posix()

    def configured_afresh(self) -> bool:
        (words,) = self.fake.ran("--preset")
        return "--fresh" in words

    def test_a_cache_of_the_pinned_compiler_is_configured_as_it_stands(self):
        self.stale_cache(self.compiler_of(self.preset))
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        self.assertFalse(self.configured_afresh())

    def test_a_cache_of_another_llvm_inside_the_roots_is_not_refused_and_is_configured_afresh(self):
        self.stale_cache(self.other_llvm())
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        self.assertTrue(self.configured_afresh())

    def test_a_cache_whose_record_differs_from_it_is_configured_afresh(self):
        self.stale_cache(self.compiler_of(self.preset), self.other_llvm())
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        self.assertTrue(self.configured_afresh())

    def test_a_cache_with_no_record_is_configured_afresh(self):
        self.stale_cache(self.compiler_of(self.preset))
        shutil.rmtree(self.fake.directory / "CMakeFiles")
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        self.assertTrue(self.configured_afresh())

    def test_a_cache_with_no_compiler_is_configured_afresh(self):
        self.stale_cache(self.compiler_of(self.preset))
        (self.fake.directory / cmake_cache.CACHE_NAME).write_text("CMAKE_BUILD_TYPE:STRING=Debug\n")
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        self.assertTrue(self.configured_afresh())

    def test_a_cached_and_a_recorded_compiler_spelt_in_another_case_and_with_backslashes_are_the_pinned_one(self):
        spelt = str(Path(self.compiler_of(self.preset))).upper()
        self.assertNotEqual(spelt, self.compiler_of(self.preset))
        self.stale_cache(spelt, spelt)
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        self.assertFalse(self.configured_afresh())

    def test_a_record_that_names_no_compiler_is_a_missing_one_and_is_configured_afresh(self):
        for recorded, records_a_compiler in (("", True), (None, False)):
            with self.subTest(recorded=recorded, records_a_compiler=records_a_compiler):
                self.stale_cache(self.compiler_of(self.preset), recorded, records_a_compiler=records_a_compiler)
                self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
                self.assertTrue(self.configured_afresh())

    def test_a_record_that_configure_writes_with_no_compiler_is_refused(self):
        for recorded, records_a_compiler in (("", True), (None, False)):
            with self.subTest(recorded=recorded, records_a_compiler=records_a_compiler):
                self.fake.recorded, self.fake.records_a_compiler = recorded, records_a_compiler
                report = self.configure_afresh()
                self.assertEqual(report.verdict, Verdict.INCOMPLETE)
                self.assertIn(f"{cmake_cache.COMPILER_RECORD} naming no compiler is not the pinned compiler",
                              report.notes[0])

    def test_a_cache_that_leaves_the_roots_is_refused_and_not_configured_afresh(self):
        self.stale_cache("clang++")
        report = self.perform("configure")
        self.assertEqual(report.verdict, Verdict.INCOMPLETE)
        self.assertRegex(report.notes[0], REFUSED)
        self.assertEqual(self.fake.calls, [])

    def test_a_compiler_that_is_not_the_pinned_one_is_refused_after_configure_in_the_cache_and_in_the_record(self):
        elsewhere = (self.visual_studio / "elsewhere" / "clang++.exe").as_posix()
        pinned = self.compiler_of(self.preset)
        for compiler, recorded, named in ((elsewhere, None, elsewhere), (pinned, elsewhere, elsewhere),
                                          (self.other_llvm(), None, "inside another LLVM")):
            with self.subTest(compiler=compiler, recorded=recorded):
                self.fake.compiler, self.fake.recorded = compiler, recorded
                report = self.configure_afresh()
                self.assertEqual(report.verdict, Verdict.INCOMPLETE)
                self.assertRegex(report.notes[0], PINNED_REFUSED)
                self.assertIn(named, report.notes[0])

    def test_a_configured_preset_with_no_record_is_refused(self):
        self.fake.writes_record = False
        report = self.perform("configure")
        self.assertEqual(report.verdict, Verdict.INCOMPLETE)
        self.assertIn(f"no {cmake_cache.COMPILER_RECORD} under", report.notes[0])

    def test_a_cached_tool_inside_visual_studio_s_llvm_is_refused_for_every_preset(self):
        tool = (self.visual_studio / hosts.host_api.VISUAL_STUDIO_LLVM / "x64" / "bin" / "llvm-ar.exe").as_posix()
        for preset in (LOOP, "windows_msvc"):
            with self.subTest(preset=preset):
                self.fake.extra_cache = f"CMAKE_AR:FILEPATH={tool}\n"
                report = self.configure_afresh(preset)
                self.assertEqual(report.verdict, Verdict.INCOMPLETE)
                self.assertIn("inside another LLVM, not opened: ", report.notes[0])

    def test_a_caller_s_llvm_variable_changes_nothing_even_where_the_toolchain_holds_it(self):
        self.configure_with_hostile_llvm_variable("C:/hostile")
        (_, environment), = self.fake.calls
        self.assertEqual(environment[toolchains.LLVM_VARIABLE], (self.root / "llvm").as_posix())


@windows_only("the pinned install under WSL; test_pin_checks and test_toolchain_provisioned hold this host's")
class LinuxClangTest(BuildsTest):
    """The pinned install's clang is held in WSL to the checks that Windows clang meets, before CMake configures."""

    preset = "linux_clang"

    def setUp(self):
        super().setUp()
        accept_every_tool(self)

    def refused_before_configure(self, pattern: str) -> None:
        report = self.perform("configure")
        self.assertEqual(report.verdict, Verdict.INCOMPLETE)
        self.assertRegex(report.notes[0], pattern)
        self.assertEqual(self.fake.ran("--preset"), [])

    def test_the_pinned_clang_is_asked_by_absolute_path_and_only_cmake_is_given_the_root(self):
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        clang = hosts.LINUX_SIDE.tool("clang++")
        self.assertEqual(len(self.fake.ran(clang, "--version")), 1)
        root = f"{toolchains.LLVM_VARIABLE}={hosts.LINUX_SIDE.root}"
        (given,) = [words for words, _ in self.fake.calls if root in words]
        self.assertIn("cmake", given)

    def test_another_version_is_refused_before_configure(self):
        self.fake.clang_version = "clang version 21.1.8"
        self.refused_before_configure("and the pin is 22.1.8")

    def test_each_path_that_leaves_usr_or_enters_another_llvm_or_names_a_configuration_file_is_refused(self):
        cases = ((" /usr/include", " /opt/include", {}, "outside the allowed roots, not opened: /opt/include"),
                 (" /usr/include", " /usr/lib/llvm-21/lib/clang/21/include", {}, "inside another LLVM"),
                 (" /usr/include", " /usr/include", {"/usr/include": "/opt/include"},
                  "outside the allowed roots, not opened"),
                 (" /usr/include", " /usr/include", {"/usr/include": "/usr/lib/llvm-21/include"},
                  "inside another LLVM"),
                 ("InstalledDir:", "Configuration file: /usr/local/lib/llvm-22.1.8/bin/clang.cfg\nInstalledDir:", {},
                  "configuration file"))
        for old, new, links, pattern in cases:
            with self.subTest(new=new, links=links):
                self.fake.clang_report = LINUX_REPORT.replace(old, new)
                self.fake.links = links
                self.refused_before_configure(pattern)

    def test_a_clang_that_fails_a_question_is_refused_before_configure(self):
        questions = (("version_code", "and the pin is 22.1.8"),
                     ("resource_code", "clang -print-resource-dir failed: it broke"),
                     ("report_code", "clang -v for x86_64-linux-gnu failed: it broke"))
        for attribute, pattern in questions:
            with self.subTest(attribute=attribute):
                setattr(self.fake, attribute, 1)
                self.refused_before_configure(pattern)
                setattr(self.fake, attribute, 0)

    def configure_over_cache_of(self, compiler: str, links: dict[str, str]) -> list[str]:
        """The words of the configure that follows an earlier one that cached this compiler."""
        self.stale_cache(compiler, links=links)
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        (words,) = self.fake.ran("--preset")
        return words

    def test_a_stale_cache_of_another_llvm_is_configured_afresh(self):
        words = self.configure_over_cache_of("/usr/bin/clang++", {"/usr/bin/clang++": "/usr/lib/llvm-21/bin/clang"})
        self.assertIn("--fresh", words)

    def test_a_cache_whose_compiler_links_to_the_pin_is_not_configured_afresh(self):
        words = self.configure_over_cache_of("/usr/local/bin/clang++",
                                             {"/usr/local/bin/clang++": self.compiler_of(self.preset)})
        self.assertNotIn("--fresh", words)

    def test_a_compiler_that_resolves_into_another_llvm_after_configure_is_refused(self):
        self.fake.compiler = "/usr/bin/clang++"
        self.fake.links = {"/usr/bin/clang++": "/usr/lib/llvm-21/bin/clang"}
        report = self.perform("configure")
        self.assertEqual(report.verdict, Verdict.INCOMPLETE)
        self.assertIn("inside another LLVM, not opened: /usr/lib/llvm-21/bin/clang", report.notes[0])


class TestGoalTest(BuildsTest):
    """Over the verifier's loop preset, which is sanitised and so checks no parity (SSC.D651)."""

    def test_an_unfiltered_run_holds_with_its_count_its_reds_and_the_smoke(self):
        report = self.perform("test")
        self.assertEqual((report.verdict, report.figure), (Verdict.PASS, "3 passed, red: skeleton.suite.broken"))
        self.assertEqual(len(self.fake.stage_calls()), 5)  # configure, build, ctest, list, smoke
        (ctest,) = self.fake.ran("--no-tests=error")
        self.assertEqual(ctest[ctest.index("-R") + 1], r"^(skeleton\.other|skeleton\.suite)$")
        for needed in ("--output-on-failure", "--test-output-truncation", "head"):
            self.assertIn(needed, ctest)
        self.assertEqual(ctest[ctest.index("--parallel") + 1], "8")
        self.assertNotIn(builds.FILTER_VARIABLE, self.fake.stage_calls()[2][1])

    def test_an_unfiltered_sanitised_run_checks_the_pictures_and_runs_no_parity(self):
        self.fake.parity_code = 1
        report = self.perform("test")
        self.assertEqual(report.verdict, Verdict.PASS)
        self.drawing.assert_called_once()
        parity = self.executable(builds.PARITY_TARGET)
        self.assertEqual([words for words, _ in self.fake.calls if words[-1].endswith(parity)], [])

    def test_a_filter_runs_and_judges_only_what_it_selects_and_runs_no_smoke(self):
        self.fake.reports = reports_of(("skeleton.other", case_xml("three")))
        report = self.perform("test", "skeleton.other")
        self.assertEqual((report.verdict, report.figure), (Verdict.PASS, "1 passed, red: none"))
        (ctest,) = [call for call in self.fake.calls if "--no-tests=error" in call[0]]
        self.assertEqual(ctest[0][ctest[0].index("-R") + 1], r"^(skeleton\.other)$")
        self.assertEqual(ctest[1][builds.FILTER_VARIABLE], "skeleton.other")
        self.assertEqual(len(self.fake.stage_calls()), 4)  # configure, build, ctest, list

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

    def test_an_unfiltered_run_checks_the_pictures_after_the_suites_and_a_filtered_one_does_not(self):
        self.drawing.return_value = ["single_one: exit 1, not 0"]
        report = self.perform("test")
        self.assertEqual(report.verdict, Verdict.FAIL)
        self.assertIn("single_one: exit 1, not 0", report.notes)
        self.drawing.reset_mock()
        self.fake.reports = reports_of(("skeleton.other", case_xml("three")))
        self.assertEqual(self.perform("test", "skeleton.other").verdict, Verdict.PASS)
        self.drawing.assert_not_called()

    def test_a_failed_build_leaves_no_pictures_to_compare(self):
        self.write(f"repo/{builds.picture_directory(LOOP)}/stale.svg", "stale")
        self.fake.build_code = 1
        self.assertEqual(self.perform("test").verdict, Verdict.FAIL)
        self.assertFalse((self.repository / builds.picture_directory(LOOP)).exists())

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
        name = self.executable(builds.TESTS_TARGET)
        (self.repository / "build" / LOOP / "tests" / name).unlink()
        report = self.perform("test")
        self.assertEqual(report.verdict, Verdict.FAIL)
        self.assertTrue(report.notes[0].startswith(f"expected one {name}"))


class ParityCheckTest(BuildsTest):
    """Over the host's reference preset, which is not sanitised and so checks parity (SSC.D651)."""

    preset = hosts.ROSTER.reference

    def test_an_unfiltered_run_holds_with_the_smoke_and_parity(self):
        report = self.perform("test")
        self.assertEqual((report.verdict, report.figure), (Verdict.PASS, "3 passed, red: skeleton.suite.broken"))
        self.assertEqual(len(self.fake.stage_calls()), 6)  # configure, build, ctest, list, smoke, parity

    def test_ctest_the_test_list_the_smoke_and_parity_run_in_the_bare_environment(self):
        self.assertEqual(self.perform("test").verdict, Verdict.PASS)
        bare = programs.bare_environment()
        stages = self.fake.stage_calls()
        self.assertNotEqual(stages[0][1], bare)
        self.assertEqual([environment for _, environment in stages[2:]], [bare, bare, bare, bare])

    def test_an_unfiltered_run_shows_what_parity_says_and_keeps_it_out_of_the_figure(self):
        verdict, lines = captured(lambda: builds.print_report(self.perform("test")))
        self.assertEqual(verdict, Verdict.PASS)
        self.assertEqual(lines, [self.fake.parity_output.rstrip(),
                                 f"{self.preset}: PASS 3 passed, red: skeleton.suite.broken"])

    def test_a_parity_difference_fails_the_preset_and_every_differing_id_is_shown(self):
        ids = [f"differs single_{number}" for number in range(sessions.SHOWN_LINES + 1)]
        self.fake.parity_code, self.fake.parity_output = 1, "".join(f"{each}\n" for each in ids)
        verdict, lines = captured(lambda: builds.print_report(self.perform("test")))
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertEqual(lines[:len(ids)], ids)
        self.assertIn("  the parity check exited with 1", lines)
        self.assertIn("  parity said no", lines)

    def test_parity_runs_after_the_pictures(self):
        order = []
        self.drawing.side_effect = lambda _session: order.append("pictures") or []
        with mock.patch.object(builds, "parity_problems", lambda _session: order.append("parity") or []):
            self.assertEqual(self.perform("test").verdict, Verdict.PASS)
        self.assertEqual(order, ["pictures", "parity"])

    def test_a_filtered_run_checks_no_parity(self):
        self.fake.reports = reports_of(("skeleton.other", case_xml("three")))
        self.assertEqual(self.perform("test", "skeleton.other").verdict, Verdict.PASS)
        self.assertEqual(len(self.fake.stage_calls()), 4)  # configure, build, ctest, list

    def test_only_the_sanitised_presets_check_no_parity(self):
        self.assertLessEqual(set(hosts.SANITISED_PRESETS), set(hosts.PRESETS))
        for preset in hosts.PRESETS:
            with self.subTest(preset=preset):
                self.assertEqual(builds.checks_parity(sessions.Session(preset, self.toolchain)),
                                 preset not in hosts.SANITISED_PRESETS)

    def test_parity_runs_under_an_arm64_presets_emulator(self):
        self.write_targets("linux_arm64_gcc")
        session = sessions.Session("linux_arm64_gcc", self.toolchain)
        self.fake.calls.clear()
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(builds.parity_problems(session), [])
        (words,) = self.fake.ran(builds.ARM_EMULATOR[0])
        self.assertTrue(words[-1].endswith(builds.PARITY_TARGET), words)


class PictureOperationsTest(ScratchDirectory):
    """The picture check, the comparison and `render` over a stand-in for the built `skeleton_svg`."""

    def setUp(self):
        super().setUp()
        lines = "".join(f"case {case.suite} {case.name} upstream {case.roster} {case.title}\n" for case in CASES)
        self.write(pictures.INDEX, f"skeleton_index 1\ncases {len(CASES)}\n{lines}end\n")
        self.svg = FakeSvg(self.root)
        self.session = sessions.Session(hosts.ROSTER.reference, None)
        for patch in (mock.patch.object(toolchains, "REPOSITORY", self.root),
                      mock.patch.object(builds, "build", mock.Mock(return_value="")),
                      mock.patch.object(builds, "find_target", mock.Mock(return_value=Path("skeleton_svg"))),
                      mock.patch.object(builds, "run_built",
                                        lambda _session, _tool, *arguments: done(self.svg(*arguments)))):
            patch.start()
            self.addCleanup(patch.stop)

    def compare(self, *presets: str) -> tuple[Verdict, str]:
        printed = io.StringIO()
        with contextlib.redirect_stdout(printed):
            verdict = builds.compare_pictures(presets)
        return verdict, printed.getvalue()

    def test_the_picture_check_draws_the_roster_into_an_emptied_directory(self):
        directory = self.root / builds.picture_directory(hosts.ROSTER.reference)
        self.write(f"{builds.picture_directory(hosts.ROSTER.reference)}/stale.svg", "stale")
        self.assertEqual(builds.picture_problems(self.session), [])
        self.assertEqual(sorted(path.name for path in directory.iterdir()), sorted(case.picture for case in CASES))
        self.svg.exits[CASES[0].path] = pictures.UNREAD
        self.assertEqual(builds.picture_problems(self.session), ["single_case_0: exit 1, not 0"])

    def test_the_comparison_passes_equal_pictures_and_fails_a_changed_byte(self):
        presets = ("windows_msvc", "linux_gcc")
        for preset in presets:
            builds.picture_problems(sessions.Session(preset, None))
        self.assertEqual(self.compare(*presets), (Verdict.PASS, "pictures: PASS\n"))
        changed = self.root / builds.picture_directory("linux_gcc") / CASES[3].picture
        changed.write_bytes(changed.read_bytes() + b" ")
        verdict, printed = self.compare(*presets)
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertIn("single_case_3: ", printed)

    def test_the_comparison_is_incomplete_for_a_preset_with_no_pictures(self):
        for drawn, undrawn in (("windows_msvc", "linux_gcc"), ("linux_gcc", "windows_msvc")):
            with self.subTest(undrawn=undrawn):
                pictures.remove_directory(self.root / builds.picture_directory(undrawn))
                builds.picture_problems(sessions.Session(drawn, None))
                self.assertEqual(self.compare("windows_msvc", "linux_gcc"),
                                 (Verdict.INCOMPLETE, f"  {undrawn}: no pictures to compare\npictures: INCOMPLETE\n"))

    def test_a_changed_byte_outranks_a_preset_with_no_pictures(self):
        for preset in ("windows_msvc", "linux_gcc"):
            builds.picture_problems(sessions.Session(preset, None))
        changed = self.root / builds.picture_directory("linux_gcc") / CASES[3].picture
        changed.write_bytes(changed.read_bytes() + b" ")
        verdict, printed = self.compare("windows_msvc", "linux_gcc", "linux_clang")
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertIn("linux_clang: no pictures to compare", printed)

    def test_render_shows_what_it_drew_and_says_what_it_did_not(self):
        directory = self.root / builds.RENDER_DIRECTORY
        self.write(f"{builds.RENDER_DIRECTORY}/stale.svg", "stale")
        figure = builds.render_of(CASES[:2])(self.session)
        self.assertEqual(figure, "2 drawn, shown in build/render/index.html")
        self.assertEqual(sorted(path.name for path in directory.iterdir()),
                         ["index.html", "single_case_0.svg", "single_case_1.svg"])
        self.svg.text[CASES[1].path] = None
        with self.assertRaises(sessions.BuildFailure) as failure:
            builds.render_of(CASES[:2])(self.session)
        self.assertEqual(failure.exception.lines, ("single_case_1: wrote no file",))
        self.assertTrue((directory / pictures.PAGE).is_file())


class ViewerCheckTest(BuildsTest):
    preset = hosts.ROSTER.viewer
    holed_case = pictures.Case(suite="holed", name="one_hole", roster="clean", title="one hole")

    def setUp(self):
        super().setUp()
        self.write(f"repo/build/{self.preset}/tests/{self.executable(builds.FRAME_TARGET)}", "")
        self.write(f"repo/build/{self.preset}/demo/viewer/{self.executable(builds.VIEWER_TARGET)}", "")
        # BuiltVersionsTest holds the line that says what stands for the pins.
        patch = mock.patch.object(hosts, "ROSTER", hosts.ROSTER._replace(substitutes_window_pins=False))
        patch.start()
        self.addCleanup(patch.stop)
        case = self.holed_case
        index = f"case {case.suite} {case.name} upstream {case.roster} {case.title}\n"
        self.write(f"repo/{pictures.INDEX}", f"skeleton_index 1\ncases 1\n{index}end\n")

    def check(self, report: lint.Report) -> tuple[Verdict, list[str], mock.Mock]:
        with mock.patch.object(lint, "window_report", return_value=report) as window:
            verdict, lines = captured(lambda: builds.check_viewer(self.toolchain))
        return verdict, lines, window

    def test_it_builds_the_viewer_preset_and_then_tidies_the_window_against_what_the_build_fetched(self):
        _, _, window = self.check(lint.Report([], []))
        self.assertEqual(len(self.fake.ran("--preset", hosts.ROSTER.viewer)), 1)
        self.assertEqual(len(self.fake.ran("--build", f"build/{hosts.ROSTER.viewer}")), 1)
        window.assert_called_once()
        self.assertEqual(window.call_args.args[:2], (self.toolchain, self.repository))

    def test_a_clean_build_and_tidy_then_runs_the_frame_check_twice_on_a_holed_roster_case_and_passes(self):
        verdict, lines, _ = self.check(lint.Report([], []))
        self.assertEqual(verdict, Verdict.PASS)
        first, second = [call for call, _ in self.fake.calls if call[0].endswith(self.executable(builds.FRAME_TARGET))]
        case = self.holed_case
        self.assertEqual(Path(first[1]), self.repository / case.path)
        self.assertEqual(Path(second[1]), self.repository / case.path)
        self.assertEqual(Path(first[2]), self.repository / builds.FRAME_DIRECTORY / f"{case.case_id}.png")
        self.assertEqual(Path(second[2]), self.repository / builds.FRAME_DIRECTORY / f"{case.case_id}.second.png")
        self.assertRegex(lines[-1], f"^{self.preset}: PASS frame check held, {builds.FRAME_DIRECTORY}/")

    def test_two_runs_that_write_different_bytes_fail_the_preset(self):
        self.fake.frame_images = (b"png one", b"png two")
        verdict, lines, _ = self.check(lint.Report([], []))
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertRegex(lines[0], "two runs of the frame check wrote different bytes")

    def test_a_frame_check_that_fails_fails_the_preset_with_what_it_said(self):
        self.fake.frame_code = 1
        verdict, lines, _ = self.check(lint.Report([], []))
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertIn("  the frame check failed with exit code 1", lines)
        self.assertIn("  frame check said no", lines)

    def test_a_frame_check_that_writes_no_image_fails_the_preset(self):
        self.fake.frame_writes_image = False
        verdict, lines, _ = self.check(lint.Report([], []))
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertRegex(lines[0], f"the frame check wrote no build/{self.preset}/check/")

    def test_an_image_left_by_an_earlier_run_is_not_taken_for_this_ones(self):
        self.write(f"repo/{builds.FRAME_DIRECTORY}/{self.holed_case.case_id}.png", "old")
        self.fake.frame_writes_image = False
        verdict, _, _ = self.check(lint.Report([], []))
        self.assertEqual(verdict, Verdict.FAIL)

    def test_an_index_with_no_holed_roster_case_leaves_the_preset_incomplete(self):
        self.write(f"repo/{pictures.INDEX}", "skeleton_index 1\ncases 0\nend\n")
        verdict, lines, _ = self.check(lint.Report([], []))
        self.assertEqual(verdict, Verdict.INCOMPLETE)
        self.assertIn("  refused: the committed index names no holed roster case", lines)

    def test_the_viewer_is_run_on_a_case_file_it_cannot_read_and_then_on_too_many_arguments(self):
        verdict, _, _ = self.check(lint.Report([], []))
        self.assertEqual(verdict, Verdict.PASS)
        first, second = [call for call, _ in self.fake.calls if call[0].endswith(self.executable(builds.VIEWER_TARGET))]
        self.assertEqual(Path(first[1]), self.repository / builds.FRAME_DIRECTORY / "no_such.case")
        self.assertEqual(second[1:], ["a", "b"])

    def test_a_viewer_that_opens_for_a_case_file_it_cannot_read_fails_the_preset_naming_it(self):
        self.fake.viewer_unread_code = 0
        verdict, lines, _ = self.check(lint.Report([], []))
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertRegex(lines[0], "the viewer given .*no_such.case exited with 0, not 1")

    def test_a_viewer_that_opens_for_too_many_arguments_fails_the_preset_naming_it(self):
        self.fake.viewer_usage_code = 0
        verdict, lines, _ = self.check(lint.Report([], []))
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertEqual(lines[0], "  the viewer given a b exited with 0, not 2")

    def test_a_tidy_finding_fails_the_preset_and_is_named_by_its_line(self):
        found = Finding("demo/viewer/a.cpp", 3, "misc-include-cleaner", "no header providing vector")
        verdict, lines, _ = self.check(lint.Report([found], []))
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertEqual(lines, ["  demo/viewer/a.cpp:3: misc-include-cleaner: no header providing vector",
                                 f"{self.preset}: FAIL"])

    def test_a_finding_outranks_a_tidy_that_could_not_run_on_another_file_and_both_are_named(self):
        found = Finding("demo/viewer/a.cpp", 3, "misc-include-cleaner", "unused")
        verdict, lines, _ = self.check(lint.Report([found], ["clang-tidy failed on b.cpp"]))
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertEqual(lines, ["  demo/viewer/a.cpp:3: misc-include-cleaner: unused",
                                 "  refused: clang-tidy failed on b.cpp", f"{self.preset}: FAIL"])

    def test_only_a_download_that_failed_leaves_a_failed_configure_incomplete(self):
        """A wrong hash is retried and given up without a transfer error, and it fails (viewer 8)."""
        transfer = ("  Each download failed!\n\n    error: downloading 'https://github.com/a.tar.gz' failed\n"
                    "        status_code: 6\n")
        for error, expected in ((transfer, Verdict.INCOMPLETE), ("  Each download failed!\n", Verdict.FAIL)):
            with self.subTest(expected=expected):
                self.fake.configure_code, self.fake.configure_error = 1, error
                (self.repository / "build" / hosts.ROSTER.viewer / "CMakeCache.txt").unlink(missing_ok=True)
                self.fake.calls.clear()
                verdict, lines, window = self.check(lint.Report([], []))
                self.assertEqual((verdict, lines[-1]), (expected, f"{self.preset}: {expected.name}"))
                self.assertEqual(self.fake.ran("--build"), [])
                window.assert_not_called()
                named = any("neither held in build/downloads nor downloadable" in line for line in lines)
                self.assertEqual(named, expected == Verdict.INCOMPLETE)

    def test_a_tidy_that_could_not_run_leaves_the_preset_incomplete_with_its_reason(self):
        verdict, lines, _ = self.check(lint.Report([], ["clang-tidy failed on b.cpp"]))
        self.assertEqual(verdict, Verdict.INCOMPLETE)
        self.assertIn("  refused: clang-tidy failed on b.cpp", lines)

    def test_a_failed_build_fails_before_anything_is_tidied(self):
        self.fake.build_code = 1
        verdict, lines, window = self.check(lint.Report([], []))
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertEqual(lines[-1], f"{self.preset}: FAIL")
        window.assert_not_called()


class ViewerRunTest(BuildsTest):
    preset = hosts.ROSTER.viewer

    def setUp(self):
        super().setUp()
        self.write(f"repo/build/{self.preset}/demo/viewer/{self.executable(builds.VIEWER_TARGET)}", "")

    def run_viewer(self, case_file: Path | None, code: int = 0) -> tuple[Verdict, list[str], mock.Mock]:
        with mock.patch.object(programs, "stream", return_value=code) as stream:
            verdict, lines = captured(lambda: builds.run_viewer(self.toolchain, case_file))
        return verdict, lines, stream

    def test_it_builds_then_runs_the_window_with_no_limit_on_the_starting_input(self):
        verdict, lines, stream = self.run_viewer(None)
        self.assertEqual((verdict, lines), (Verdict.PASS, [f"{self.preset}: PASS closed"]))
        self.assertEqual(len(self.fake.ran("--build", f"build/{hosts.ROSTER.viewer}")), 1)
        command, _environment, _cwd = stream.call_args.args
        self.assertEqual(Path(command[0]).name, self.executable(builds.VIEWER_TARGET))
        self.assertEqual(len(command), 1)
        self.assertEqual(stream.call_args.kwargs, {})

    def test_it_gives_the_window_the_case_file_it_is_handed(self):
        case_file = self.repository / "tests/oracle/cases/holed/one_hole.case"
        _, _, stream = self.run_viewer(case_file)
        self.assertEqual(Path(stream.call_args.args[0][1]), case_file)

    def test_a_viewer_that_exits_with_a_code_fails_the_preset(self):
        verdict, lines, _ = self.run_viewer(None, code=3)
        self.assertEqual((verdict, lines[0]), (Verdict.FAIL, "  the viewer exited with 3"))


class OperationTest(unittest.TestCase):
    def captured_run(self, goal: builds.Goal, presets: Sequence[str]) -> tuple[Verdict, list[str]]:
        return captured(lambda: builds.run_goal(goal, presets, mock.sentinel.toolchain))

    def test_each_preset_runs_and_prints_in_turn_in_the_declared_order_and_the_worst_verdict_is_returned(self):
        reports = {"linux_gcc_fma": PresetReport("linux_gcc_fma", Verdict.PASS, "4 passed, red: none", ()),
                   "linux_gcc": PresetReport("linux_gcc", Verdict.FAIL, "", ("one", "two")),
                   "linux_clang": PresetReport("linux_clang", Verdict.INCOMPLETE, "", ("refused: no wsl",))}
        def stage(_goal: builds.Goal, session: sessions.Session) -> PresetReport:
            print(f"starting {session.preset}")
            return reports[session.preset]

        with mock.patch.object(builds, "perform", stage):
            verdict, lines = self.captured_run(builds.test, ["linux_gcc_fma", "linux_gcc", "linux_clang"])
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertEqual(lines, ["starting linux_gcc_fma", "linux_gcc_fma: PASS 4 passed, red: none",
                                 "starting linux_gcc", "  one", "  two", "linux_gcc: FAIL",
                                 "starting linux_clang", "  refused: no wsl", "linux_clang: INCOMPLETE"])

    def test_an_unforeseen_error_leaves_its_preset_incomplete_and_the_run_goes_on(self):
        def goal(session: sessions.Session) -> str:
            if session.preset == "linux_gcc_fma":
                raise sessions.BuildFailure(["broken"])
            if session.preset == "linux_gcc":
                raise KeyError("unforeseen")
            return "1 passed, red: none"

        verdict, lines = self.captured_run(goal, ["linux_gcc_fma", "linux_gcc", "linux_clang"])
        self.assertEqual(verdict, Verdict.FAIL)
        self.assertIn("  KeyError: 'unforeseen'", lines)
        self.assertEqual([line for line in lines if not line.startswith(" ")],
                         ["linux_gcc_fma: FAIL", "linux_gcc: INCOMPLETE", "linux_clang: PASS 1 passed, red: none"])

    def test_an_unknown_preset_is_refused_before_any_runs(self):
        with mock.patch.object(builds, "perform") as perform, self.assertRaises(Refusal):
            builds.run_goal(builds.build, ["linux_gcc_fma", "nope"], mock.sentinel.toolchain)
        perform.assert_not_called()


class BuiltVersionsTest(ScratchDirectory):
    def test_the_two_versions_are_read_from_the_sources_built(self):
        self.write("SDL3/include/SDL3/SDL_version.h", "#define SDL_MAJOR_VERSION   3\n#define SDL_MINOR_VERSION   4\n"
                                                     "#define SDL_MICRO_VERSION   18\n")
        self.write("IMGUI/imgui.h", '#define IMGUI_VERSION       "1.93.1 WIP"\n')
        self.assertEqual((builds.sdl_version(self.root / "SDL3"), builds.imgui_version(self.root / "IMGUI")),
                         ("3.4.18", "1.93.1 WIP"))

    def prove(self, substitutes: bool) -> list[str]:
        session = sessions.Session(hosts.ROSTER.viewer, mock.sentinel.toolchain)
        sources = (self.write("SDL3/a", "").parent, self.write("IMGUI/a", "").parent)
        with mock.patch.object(hosts, "ROSTER", hosts.ROSTER._replace(substitutes_window_pins=substitutes)), \
                mock.patch.object(builds, "build"), mock.patch.object(builds, "tidy_window"), \
                mock.patch.object(builds, "check_refusals"), \
                mock.patch.object(builds, "check_frames", return_value="held"), \
                mock.patch.object(lint_tidy, "window_source_roots", return_value=sources), \
                mock.patch.object(builds, "sdl_version", return_value="9.9.9"), \
                mock.patch.object(builds, "imgui_version", return_value="8.8"):
            figure, lines = captured(lambda: builds.prove_window(session))
        self.assertEqual(figure, "held")
        return lines

    def test_viewer_check_prints_what_stands_for_the_pins_before_it_runs_the_check(self):
        self.assertEqual(self.prove(True), ["built: SDL 9.9.9, Dear ImGui 8.8"])

    def test_viewer_check_prints_no_versions_where_the_pins_are_built(self):
        self.assertEqual(self.prove(False), [])


if __name__ == "__main__":
    unittest.main()
