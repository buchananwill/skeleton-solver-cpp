"""Tests for what a Linux preset's compiler and cached tools must be on this host, driven through `builds.configure` and
`builds.test` over a stand-in for the programs. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

from pathlib import Path
from unittest import mock

import builds
import hosts
import pin_checks
import programs
import sessions
import toolchains
from programs import Refusal
from sessions import Session
from test_builds import MANIFEST, FakePrograms
from test_support import ScratchDirectory, accept_every_tool, posix_only
from toolchain_layout import LLVM_VERSION
from toolchains import Toolchain
from verdicts import Verdict

OUTSIDE_THE_ROOTS = "outside the allowed roots, not opened"


def provisioned_report(*paths: str) -> str:
    return "\n".join(["clang version 22.1.5", f"InstalledDir: {hosts.LINUX_SIDE.root}/bin",
                      "#include <...> search starts here:", *(f" {path}" for path in paths), "End of search list.", ""])


@posix_only("the refusals of this host's toolchain")
class NativeConfigureTest(ScratchDirectory):
    preset = "linux_gcc"

    def setUp(self):
        super().setUp()
        accept_every_tool(self)
        self.repository = self.root / "repo"
        self.write("repo/tests/test_manifest.txt", MANIFEST)
        self.write("repo/Notes/ISSUE-broken.md", "skeleton.suite.broken\n")
        self.toolchain = Toolchain(environment={"PATH": "built"}, installation=None, roots=(self.root,),
                                   clang=Path("c"), clang_format=Path("f"), clang_tidy=Path("t"),
                                   description="the test's")
        self.fake = FakePrograms(self.repository, self.preset)
        self.fake.compiler = hosts.LINUX_SIDE.gcc_tool("g++")
        self.fake.clang_version = "clang version 22.1.5"
        self.fake.clang_report = provisioned_report(f"{hosts.LINUX_SIDE.root}/include")
        self.fake.resource_directory = f"{hosts.LINUX_SIDE.root}/lib/clang/22"
        for patch in (mock.patch.object(toolchains, "REPOSITORY", self.repository),
                      mock.patch.object(builds, "picture_problems", return_value=[]),
                      mock.patch.object(programs, "run", self.fake)):
            patch.start()
            self.addCleanup(patch.stop)

    def perform(self, goal: str, preset: str | None = None) -> builds.PresetReport:
        self.fake.directory = self.repository / "build" / (preset or self.preset)
        return builds.perform(getattr(builds, goal), Session(preset or self.preset, self.toolchain))

    def refused(self, pattern: str, preset: str | None = None) -> None:
        report = self.perform("configure", preset)
        self.assertEqual(report.verdict, Verdict.INCOMPLETE, report.notes)
        self.assertRegex(report.notes[0], pattern)

    def test_a_gcc_preset_configures_by_the_absolute_cmake_with_the_two_roots(self):
        self.assertEqual(self.perform("configure").verdict, Verdict.PASS)
        (words,) = self.fake.ran("--preset", self.preset)
        self.assertEqual(words[0], "/usr/bin/cmake")
        (_, environment), = [call for call in self.fake.calls if call[0] == words]
        self.assertEqual(environment[toolchains.GCC_VARIABLE], hosts.LINUX_SIDE.gcc_bin)
        self.assertEqual(environment[toolchains.LLVM_VARIABLE], hosts.LINUX_SIDE.root)

    def test_a_gcc_preset_cached_with_the_host_s_g_plus_plus_is_not_the_pinned_compiler(self):
        self.fake.compiler = "/usr/bin/g++"
        self.refused("/usr/bin/g\\+\\+ is not the pinned compiler")

    def test_a_c_compiler_cached_from_the_host_is_not_the_pinned_one_and_the_pinned_one_passes(self):
        pinned = hosts.LINUX_SIDE.gcc_tool("gcc")
        self.fake.extra_cache = "CMAKE_C_COMPILER:FILEPATH=/usr/bin/gcc\n"
        self.refused(f"/usr/bin/gcc is not the pinned compiler {pinned}", "linux_viewer")
        self.fake.extra_cache = f"CMAKE_C_COMPILER:FILEPATH={pinned}\n"
        self.assertEqual(self.perform("configure", "linux_viewer").verdict, Verdict.PASS)

    def test_a_cached_tool_outside_the_roots_is_refused(self):
        self.fake.extra_cache = "CMAKE_AR:FILEPATH=/opt/bin/ar\n"
        self.refused(f"{OUTSIDE_THE_ROOTS}: /opt/bin/ar")

    def test_a_cached_tool_whose_link_leads_into_the_host_s_llvm_is_refused(self):
        """A link under `/usr`, which passes as spelt, and fails only once it is followed."""
        self.fake.extra_cache = "CMAKE_AR:FILEPATH=/usr/bin/llvm-ar\n"
        self.fake.links = {"/usr/bin/llvm-ar": "/usr/lib/llvm-18/bin/llvm-ar"}
        self.refused("inside another LLVM, not opened: /usr/lib/llvm-18/bin/llvm-ar")

    def test_a_cached_tool_whose_link_leads_out_of_the_roots_is_refused(self):
        self.fake.extra_cache = "CMAKE_AR:FILEPATH=/usr/bin/ar\n"
        self.fake.links = {"/usr/bin/ar": "/opt/bin/ar"}
        self.refused(f"{OUTSIDE_THE_ROOTS}: /opt/bin/ar")

    def test_a_clang_preset_configures_under_the_provisioned_compiler_and_its_own_pin(self):
        self.fake.compiler = hosts.LINUX_SIDE.tool("clang++")
        self.assertEqual(self.perform("configure", "linux_clang").verdict, Verdict.PASS)
        self.assertEqual(len(self.fake.ran(hosts.LINUX_SIDE.tool("clang++"), "--version")), 1)
        (report,) = self.fake.ran(hosts.LINUX_SIDE.tool("clang++"), "-v")
        self.assertIn("--target=x86_64-conda-linux-gnu", report)

    def test_a_clang_of_another_version_is_refused_before_cmake_runs(self):
        self.fake.clang_version = "clang version 22.1.8"
        self.refused("is version 22.1.8, and the pin is 22.1.5", "linux_clang")
        self.assertEqual(self.fake.ran("--preset"), [])

    def test_a_compiler_that_falls_back_on_the_host_s_headers_is_refused(self):
        self.fake.clang_report = provisioned_report("/usr/include")
        self.refused(f"{OUTSIDE_THE_ROOTS}: /usr/include", "linux_clang")

    def test_a_compiler_whose_reported_link_leads_to_the_host_is_refused(self):
        inside = f"{hosts.LINUX_SIDE.root}/include/link"
        self.fake.clang_report = provisioned_report(inside)
        self.fake.links = {inside: "/usr/include"}
        self.refused(f"{OUTSIDE_THE_ROOTS}: /usr/include", "linux_clang")

    def test_the_test_goal_runs_ctest_and_the_built_programs_here_and_judges_them(self):
        self.write("repo/build/linux_gcc/tests/skeleton_solver_tests", "")
        self.write("repo/build/linux_gcc/tests/smoke/skeleton_solver_smoke", "")
        self.write("repo/build/linux_gcc/tests/skeleton_solver_parity", "")
        report = self.perform("test")
        self.assertEqual((report.verdict, report.figure), (Verdict.PASS, "3 passed, red: skeleton.suite.broken"),
                         report.notes)
        (ctest,) = self.fake.ran("--no-tests=error")
        self.assertEqual(ctest[0], "/usr/bin/ctest")
        self.assertEqual(len(self.fake.ran("--gtest_list_tests")), 1)
        self.assertTrue([words for words, _ in self.fake.calls if words[0].endswith("skeleton_solver_smoke")])
        self.assertFalse([words for words, _ in self.fake.calls if "wsl" in words[0]])


@posix_only("the refusals of this host's toolchain")
class ReachTest(ScratchDirectory):
    SESSION = Session("linux_gcc", mock.sentinel.toolchain)
    CONFIGURED = "#include <...> search starts here:\n /a\nEnd of search list.\n"

    def test_a_configuration_file_inside_the_toolchain_is_accepted(self):
        root = hosts.LINUX_SIDE.root
        report = f"Configuration file: {root}/bin/x86_64-conda-linux-gnu-clang++.cfg\n{self.CONFIGURED}"
        self.assertEqual(toolchains.reported_paths(report), ["/a"])

    def test_a_configuration_file_anywhere_else_is_refused(self):
        root = hosts.LINUX_SIDE.root
        for path in ("/etc/clang/clang.cfg", f"{root}/../other/clang.cfg", f"{root}x/a"):
            with self.subTest(path=path), self.assertRaisesRegex(Refusal, "configuration file"):
                toolchains.reported_paths(f"Configuration file: {path}\n{self.CONFIGURED}")

    def test_every_configuration_file_a_report_names_is_held_to_the_roots_and_not_the_first_alone(self):
        root = hosts.LINUX_SIDE.root
        report = f"Configuration file: {root}/bin/a.cfg\nConfiguration file: /etc/clang/hostile.cfg\n{self.CONFIGURED}"
        with self.assertRaisesRegex(Refusal, "/etc/clang/hostile.cfg"):
            toolchains.reported_paths(report)

    def test_a_cached_tool_inside_the_toolchain_or_usr_passes_and_any_other_is_refused(self):
        root = hosts.LINUX_SIDE.root
        pin_checks.require_cached_path(self.SESSION, "CMAKE_AR", f"{root}/bin/llvm-ar")
        pin_checks.require_cached_path(self.SESSION, "CMAKE_MAKE_PROGRAM", "/usr/bin/ninja")
        for path in ("/opt/gcc/bin/g++", f"{root}/../other/g++"):
            with self.subTest(path=path), self.assertRaisesRegex(Refusal, "outside the allowed roots"):
                pin_checks.require_cached_path(self.SESSION, "CMAKE_CXX_COMPILER", path)

    def test_the_pinned_compiler_of_each_kind_of_preset_is_where_this_host_holds_it(self):
        self.assertEqual(pin_checks.expected_compiler(self.SESSION), hosts.LINUX_SIDE.gcc_tool("g++"))
        self.assertEqual(pin_checks.expected_compiler(Session("linux_viewer", mock.sentinel.toolchain)),
                         hosts.LINUX_SIDE.gcc_tool("g++"))
        self.assertEqual(pin_checks.expected_compiler(Session("linux_clang", mock.sentinel.toolchain)),
                         hosts.LINUX_SIDE.tool("clang++"))
        self.assertTrue(sessions.is_linux(self.SESSION))

    def test_each_tool_is_held_to_its_own_pin(self):
        def says(version: str):
            return lambda _command: mock.Mock(returncode=0, stdout=f"clang version {version}\n".encode())

        toolchains.require_version("clang", says("22.1.5"), hosts.LINUX_SIDE.clang_version)
        toolchains.require_version("clang-tidy", says("22.1.8"), LLVM_VERSION)
        with self.assertRaisesRegex(Refusal, "is version 22.1.8, and the pin is 22.1.5"):
            toolchains.require_version("clang", says("22.1.8"), hosts.LINUX_SIDE.clang_version)
        with self.assertRaisesRegex(Refusal, "is version 22.1.5, and the pin is 22.1.8"):
            toolchains.require_version("clang-tidy", says("22.1.5"), LLVM_VERSION)
