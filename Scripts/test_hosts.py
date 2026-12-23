"""Tests for which host this is and what differs by it. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import contextlib
import io
import json
import os
import re
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path
from unittest import mock

import builds
import dev
import hosts
import lint_files
import lint_lock
import lint_tidy
import pin_checks
import programs
import provision
import sessions
import toolchains
from programs import Refusal
from sessions import Session
from test_support import ScratchDirectory, posix_only, windows_only
from toolchains import REPOSITORY, Verdict

if not hosts.IS_WINDOWS:
    import posix_api

SCRIPTS = REPOSITORY / "Scripts"
ASKS_THE_PLATFORM = re.compile(r"\bsys\.platform\b|\bos\.name\b|\bplatform\.(system|platform|uname)\b")
WORKSPACE_SIX = {"linux_gcc", "linux_gcc_fma", "linux_gcc_exceptions_rtti", "linux_clang", "linux_clang_fma",
                 "linux_clang_sanitised"}


class OneAskerTest(unittest.TestCase):
    def test_the_host_is_what_the_system_says(self):
        self.assertEqual(hosts.IS_WINDOWS, sys.platform == "win32")

    def test_no_other_module_asks_which_host_this_is(self):
        askers = [path.name for path in sorted(SCRIPTS.glob("*.py"))
                  if path.name not in ("hosts.py", Path(__file__).name)
                  and ASKS_THE_PLATFORM.search(path.read_text(encoding="utf-8"))]
        self.assertEqual(askers, [])

    @posix_only("only this host can show that Windows's modules stay unloaded")
    def test_importing_the_command_here_loads_nothing_of_windows(self):
        code = ("import sys; sys.path.insert(0, sys.argv[1]); import dev, ctypes; "
                "print('windows_api' in sys.modules, 'msvcrt' in sys.modules, hasattr(ctypes, 'WinDLL'))")
        done = subprocess.run([sys.executable, "-B", "-c", code, str(SCRIPTS)], capture_output=True, text=True,
                              check=True)
        self.assertEqual(done.stdout.split(), ["False", "False", "False"])


class PresetsTest(unittest.TestCase):
    @windows_only("every preset runs on Windows with WSL")
    def test_windows_runs_every_preset_and_keeps_its_closing_and_reference_presets(self):
        self.assertEqual(builds.HOST_PRESETS, builds.PRESETS)
        self.assertEqual(builds.CLOSING_PRESETS, ("windows_clang_sanitised", "windows_msvc", "linux_gcc_fma"))
        self.assertEqual(builds.REFERENCE_PRESET, "windows_msvc")
        self.assertEqual(lint_files.VIEWER_PRESET, "windows_viewer")

    @posix_only("this host runs its own six presets")
    def test_this_host_runs_six_and_closes_on_three_of_them(self):
        self.assertEqual(set(builds.HOST_PRESETS), WORKSPACE_SIX)
        self.assertEqual(set(builds.CLOSING_PRESETS), {"linux_clang_sanitised", "linux_gcc", "linux_gcc_fma"})
        self.assertEqual(builds.REFERENCE_PRESET, "linux_gcc")
        self.assertEqual(lint_files.VIEWER_PRESET, "linux_viewer")
        self.assertEqual(builds.FRAME_DIRECTORY, "build/linux_viewer/check")

    @posix_only("this host runs its own six presets")
    def test_every_other_preset_is_refused_by_name(self):
        for preset in sorted(set(builds.PRESETS) - WORKSPACE_SIX):
            with self.subTest(preset=preset), self.assertRaisesRegex(Refusal, f"{preset} does not run on this host"):
                builds.require_preset(preset)

    def test_the_six_are_among_the_fifteen(self):
        self.assertLessEqual(WORKSPACE_SIX, set(builds.PRESETS))
        self.assertEqual(set(hosts.WORKSPACE_PRESETS), WORKSPACE_SIX)


class PresetFileTest(unittest.TestCase):
    def presets(self) -> dict[str, dict]:
        document = json.loads((REPOSITORY / "CMakePresets.json").read_text(encoding="utf-8"))
        return {each["name"]: each for each in document["configurePresets"]}

    def test_the_gcc_presets_read_the_compiler_s_root_from_the_variable(self):
        self.assertEqual(self.presets()["gcc"]["cacheVariables"]["CMAKE_CXX_COMPILER"],
                         f"$env{{{toolchains.GCC_VARIABLE}}}/g++")

    def test_the_linux_viewer_inherits_linux_gcc_and_builds_the_provisioned_sources_over_x11_alone(self):
        viewer = self.presets()["linux_viewer"]
        self.assertEqual(viewer["inherits"], "linux_gcc")
        variables = viewer["cacheVariables"]
        for option in ("SDL_WAYLAND", "SDL_KMSDRM", "SDL_LIBTHAI", "SDL_LIBURING"):
            self.assertEqual(variables[option]["value"], "OFF", option)
        self.assertEqual(variables["SKELETON_SOLVER_VIEWER"]["value"], "ON")
        root = f"$env{{{toolchains.TOOLCHAIN_VARIABLE}}}"
        self.assertEqual(variables["CMAKE_PREFIX_PATH"], root)
        self.assertEqual(variables["FETCHCONTENT_SOURCE_DIR_SDL3"], f"{root}/{provision.SDL_SOURCE.as_posix()}")
        self.assertEqual(variables["FETCHCONTENT_SOURCE_DIR_IMGUI"], f"{root}/{provision.IMGUI_SOURCE.as_posix()}")


@posix_only("the process tree of this host")
class PosixApiTest(ScratchDirectory):
    def test_a_process_has_a_start_time_and_an_unused_id_none(self):
        self.assertGreater(posix_api.creation_time(os.getpid()), 0)
        self.assertIsNone(posix_api.creation_time(0x7FFFFFF0))

    def test_the_start_time_is_field_22_whatever_the_command_name_holds(self):
        fields = " ".join(str(number) for number in range(4, 22))
        record = f"1 (a) b (c)) S {fields} 987654 rest"
        with mock.patch.object(Path, "read_text", return_value=record):
            self.assertEqual(posix_api.creation_time(1), 987654)

    def test_a_process_that_ended_and_is_not_reaped_has_none(self):
        process = subprocess.Popen([sys.executable, "-c", ""])
        deadline = time.monotonic() + 10
        while posix_api.creation_time(process.pid) is not None and time.monotonic() < deadline:
            time.sleep(0.02)
        self.assertIsNone(posix_api.creation_time(process.pid))
        process.wait()

    def test_the_home_directory_is_the_account_s_and_no_variable_moves_it(self):
        with mock.patch.dict(os.environ, {"HOME": str(self.root)}):
            moved = posix_api.profile_directory()
        self.assertNotEqual(moved, self.root)
        self.assertTrue(moved.is_absolute())

    def test_a_stop_reaches_a_grandchild_whose_parent_has_ended(self):
        told = self.root / "pid"
        grandchild = "import time; time.sleep(60)"
        parent = (f"import pathlib, subprocess, sys; child = subprocess.Popen([sys.executable, '-c', {grandchild!r}]); "
                  f"pathlib.Path({str(told)!r}).write_text(str(child.pid))")
        with posix_api.job_object(False) as job:
            process = subprocess.Popen([sys.executable, "-c", parent], **posix_api.START_OPTIONS)
            posix_api.start_in_job(job, process)
            process.wait(timeout=30)
            left = int(told.read_text())
            self.assertIsNotNone(posix_api.creation_time(left))
            posix_api.stop_job(job)
        deadline = time.monotonic() + 10
        while posix_api.creation_time(left) is not None and time.monotonic() < deadline:
            time.sleep(0.02)
        self.assertIsNone(posix_api.creation_time(left))

    def test_stopping_a_job_with_nothing_left_or_nothing_started_is_no_error(self):
        with posix_api.job_object(True) as job:
            posix_api.stop_job(job)
        process = subprocess.Popen([sys.executable, "-c", ""], **posix_api.START_OPTIONS)
        process.wait()
        with posix_api.job_object(True) as job:
            posix_api.start_in_job(job, process)

    def test_kill_on_close_stops_the_tree_as_the_block_ends(self):
        with posix_api.job_object(True) as job:
            process = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"],
                                       **posix_api.START_OPTIONS)
            posix_api.start_in_job(job, process)
        self.assertEqual(process.wait(timeout=10), -9)

    def test_the_other_api_s_name_for_a_short_name_is_the_component(self):
        self.assertEqual(posix_api.short_name(Path("/a/b")), "b")


@posix_only("flock is this host's lock")
class FlockTest(ScratchDirectory):
    def test_a_second_handle_does_not_take_the_lock_and_takes_it_once_it_is_free(self):
        with (self.root / "lock").open("a+b") as first, (self.root / "lock").open("a+b") as second:
            self.assertTrue(lint_lock.try_lock(first))
            self.assertFalse(lint_lock.try_lock(second))
            lint_lock.unlock(first)
            self.assertTrue(lint_lock.try_lock(second))

    def test_the_lock_stands_under_the_account_s_home(self):
        self.assertEqual(lint_lock.lock_folder(), posix_api.profile_directory() / ".local/share/skeleton-solver/lint")

    def test_any_other_failure_to_take_it_is_a_refusal(self):
        with (self.root / "lock").open("a+b") as handle, \
                mock.patch.object(lint_lock.fcntl, "flock", side_effect=OSError(5, "bad")), \
                self.assertRaisesRegex(Refusal, "cannot take the lint lock"):
            lint_lock.try_lock(handle)


def done_with(stdout: bytes = b"", stderr: bytes = b"", code: int = 0) -> subprocess.CompletedProcess[bytes]:
    return subprocess.CompletedProcess([], code, stdout, stderr)


@posix_only("the environment this host's presets run in")
class NativeRunTest(ScratchDirectory):
    def ran(self, words: list[str], variables: dict[str, str]) -> tuple[list[str], dict[str, str]]:
        with mock.patch.object(programs, "run", return_value=done_with()) as run:
            sessions.run_linux(words, variables)
        (command, environment), keywords = run.call_args
        self.assertEqual(keywords["cwd"], toolchains.REPOSITORY)
        self.assertEqual(keywords["seconds"], sessions.STAGE_SECONDS)
        return command, environment

    def test_a_program_runs_by_absolute_path_in_the_four_variables_and_what_a_stage_adds(self):
        hostile = {"CC": "/hostile", "LD_LIBRARY_PATH": "/hostile", "PATH": "/hostile", "HOME": "/hostile"}
        with mock.patch.dict(os.environ, hostile):
            command, environment = self.ran(["cmake", "--version"], {"ADDED": "1"})
        self.assertEqual(command, ["/usr/bin/cmake", "--version"])
        self.assertEqual(set(environment), {"PATH", "LANG", "TMPDIR", "HOME", "ADDED"})
        self.assertEqual((environment["LANG"], environment["TMPDIR"]), ("C.UTF-8", "/tmp"))
        self.assertEqual(environment["HOME"], str(posix_api.profile_directory()))

    def test_the_provisioned_bin_comes_before_the_host_s_on_the_search_path(self):
        _, environment = self.ran(["cmake"], {})
        self.assertEqual(environment["PATH"], f"{toolchains.LINUX_LLVM}/bin:{programs.LINUX_SEARCH_PATH}")

    def test_a_program_given_absolutely_keeps_its_path(self):
        command, _ = self.ran(["/somewhere/program", "a"], {})
        self.assertEqual(command, ["/somewhere/program", "a"])

    def test_a_program_the_host_does_not_give_is_refused_by_name(self):
        with self.assertRaisesRegex(Refusal, "no such tool: /usr/bin/no-such-tool-here"):
            sessions.run_linux(["no-such-tool-here"], {})

    def test_a_stage_past_its_limit_fails(self):
        with mock.patch.object(programs, "run", side_effect=programs.Timeout("ran past")), \
                self.assertRaises(sessions.BuildFailure):
            sessions.run_linux(["/bin/true"], {})

    def test_a_path_is_its_own_spelling_here(self):
        self.assertEqual(sessions.linux_path(Path("/a/b")), "/a/b")

    def test_cmake_is_given_the_three_roots(self):
        given = builds.cmake_variables(Session("linux_gcc", mock.sentinel.toolchain))
        root = toolchains.LINUX_LLVM
        self.assertEqual(given, {toolchains.LLVM_VARIABLE: root, toolchains.GCC_VARIABLE: f"{root}/bin",
                                 toolchains.TOOLCHAIN_VARIABLE: root})

    def test_only_the_window_s_three_variables_are_taken_from_the_caller(self):
        caller = {"DISPLAY": ":9", "XAUTHORITY": "/x", "XDG_RUNTIME_DIR": "/r", "OTHER": "no"}
        with mock.patch.dict(os.environ, caller):
            self.assertEqual(sessions.window_variables(), {"DISPLAY": ":9", "XAUTHORITY": "/x", "XDG_RUNTIME_DIR": "/r"})

    def test_a_window_variable_the_caller_lacks_is_left_out(self):
        with mock.patch.dict(os.environ, {"DISPLAY": ":9"}):
            os.environ.pop("XAUTHORITY", None)
            self.assertNotIn("XAUTHORITY", sessions.window_variables())

    def test_a_built_program_alone_gets_what_it_is_given(self):
        session = Session("linux_gcc", mock.sentinel.toolchain)
        with mock.patch.object(programs, "run", return_value=done_with()) as run:
            builds.run_built(session, Path("/a/program"), "x")
            self.assertNotIn("DISPLAY", run.call_args.args[1])
            builds.run_built(session, Path("/a/program"), "x", variables={"DISPLAY": ":9"})
            self.assertEqual(run.call_args.args[1]["DISPLAY"], ":9")

    def test_the_frame_check_keeps_the_window_variables(self):
        session = Session("linux_viewer", mock.sentinel.toolchain)
        image = self.write("frame.png", "png")
        case = mock.Mock(path="a.case")
        with mock.patch.object(builds, "find_target", return_value=Path("/a/check")), \
                mock.patch.dict(os.environ, {"DISPLAY": ":9"}), \
                mock.patch.object(programs, "run", return_value=done_with()) as run:
            builds.run_frame_check(session, case, image)
        self.assertEqual(run.call_args.args[1]["DISPLAY"], ":9")


@posix_only("the refusals of this host's toolchain")
class ReachTest(unittest.TestCase):
    SESSION = Session("linux_gcc", mock.sentinel.toolchain)
    CONFIGURED = "#include <...> search starts here:\n /a\nEnd of search list.\n"

    def test_a_configuration_file_inside_the_toolchain_is_accepted(self):
        report = f"Configuration file: {toolchains.LINUX_LLVM}/bin/x86_64-conda-linux-gnu-clang++.cfg\n{self.CONFIGURED}"
        self.assertEqual(toolchains.reported_paths(report), ["/a"])

    def test_a_configuration_file_anywhere_else_is_refused(self):
        for path in ("/etc/clang/clang.cfg", f"{toolchains.LINUX_LLVM}/../other/clang.cfg", f"{toolchains.LINUX_LLVM}x/a"):
            with self.subTest(path=path), self.assertRaisesRegex(Refusal, "configuration file"):
                toolchains.reported_paths(f"Configuration file: {path}\n{self.CONFIGURED}")

    def test_a_cached_tool_inside_the_toolchain_or_usr_passes_and_any_other_is_refused(self):
        pin_checks.require_cached_path(self.SESSION, "CMAKE_AR", f"{toolchains.LINUX_LLVM}/bin/llvm-ar")
        pin_checks.require_cached_path(self.SESSION, "CMAKE_MAKE_PROGRAM", "/usr/bin/ninja")
        for path in ("/opt/gcc/bin/g++", f"{toolchains.LINUX_LLVM}/../other/g++"):
            with self.subTest(path=path), self.assertRaisesRegex(Refusal, "outside the allowed roots"):
                pin_checks.require_cached_path(self.SESSION, "CMAKE_CXX_COMPILER", path)

    def test_the_host_s_llvm_stays_refused(self):
        self.assertEqual(pin_checks.other_llvms(self.SESSION), [toolchains.OTHER_LINUX_LLVM])
        with self.assertRaisesRegex(Refusal, "inside another LLVM"):
            toolchains.refuse_other_llvm("/usr/lib/llvm-18/bin/llvm-ar", pin_checks.other_llvms(self.SESSION))

    def test_each_tool_is_held_to_its_own_pin(self):
        def says(version: str):
            return lambda _command: done_with(f"clang version {version}\n".encode())

        toolchains.require_version("clang", says("22.1.5"), toolchains.LINUX_WORKSPACE_CLANG_VERSION)
        toolchains.require_version("clang-tidy", says("22.1.8"))
        with self.assertRaisesRegex(Refusal, "is version 22.1.8, and the pin is 22.1.5"):
            toolchains.require_version("clang", says("22.1.8"), toolchains.LINUX_WORKSPACE_CLANG_VERSION)
        with self.assertRaisesRegex(Refusal, "is version 22.1.5, and the pin is 22.1.8"):
            toolchains.require_version("clang-tidy", says("22.1.5"))

    def test_the_clang_presets_are_asked_about_what_they_compile_for(self):
        self.assertEqual(toolchains.LINUX_CLANG_TARGETS, ("x86_64-conda-linux-gnu",))
        self.assertEqual(toolchains.LINUX_CLANG_VERSION, "22.1.5")

    def test_no_matching_stamp_refuses_the_toolchain_by_name(self):
        with tempfile.TemporaryDirectory() as folder, \
                mock.patch.object(toolchains, "LINUX_LLVM", folder), \
                self.assertRaisesRegex(Refusal, "run python Scripts/dev.py provision"):
            toolchains.resolve()


class LintTargetsTest(unittest.TestCase):
    @posix_only("this host's lint targets")
    def test_this_host_s_lint_targets_read_against_their_provisioned_sysroots(self):
        self.assertEqual(toolchains.TARGETS, ("x86_64-linux-gnu", "aarch64-linux-gnu"))
        root = toolchains.LINUX_LLVM
        self.assertEqual(toolchains.target_flags("aarch64-linux-gnu"),
                         [f"--sysroot={root}/aarch64-conda-linux-gnu/sysroot",
                          f"--gcc-install-dir={root}/lib/gcc/aarch64-conda-linux-gnu/15.2.0"])
        flags = lint_tidy.compile_flags(REPOSITORY, "solver/src/a.cpp", "x86_64-linux-gnu", [])
        self.assertIn(f"--sysroot={root}/x86_64-conda-linux-gnu/sysroot", flags)
        self.assertIn("--no-default-config", flags)

    @posix_only("this host's viewer builds the provisioned sources")
    def test_the_window_reads_the_provisioned_sources_and_its_versions_are_theirs(self):
        root = Path(toolchains.LINUX_LLVM)
        self.assertEqual(lint_tidy.FETCHED_HEADERS,
                         (root / "sources/SDL3/include", root / "sources/IMGUI", root / "sources/IMGUI/backends"))

    @windows_only("Windows's lint targets")
    def test_windows_lint_targets_take_no_flag_of_their_own(self):
        self.assertEqual(toolchains.target_flags(toolchains.TARGETS[0]), [])


@posix_only("what this host builds in place of the pins")
class BuiltVersionsTest(ScratchDirectory):
    def test_the_two_versions_are_read_from_the_sources_built(self):
        self.write("SDL3/include/SDL3/SDL_version.h", "#define SDL_MAJOR_VERSION   3\n#define SDL_MINOR_VERSION   4\n"
                                                     "#define SDL_MICRO_VERSION   18\n")
        self.write("IMGUI/imgui.h", '#define IMGUI_VERSION       "1.93.1 WIP"\n')
        with mock.patch.object(lint_tidy, "SDL_SOURCE", self.root / "SDL3"), \
                mock.patch.object(lint_tidy, "IMGUI_SOURCE", self.root / "IMGUI"):
            self.assertEqual((builds.sdl_version(), builds.imgui_version()), ("3.4.18", "1.93.1 WIP"))

    def test_viewer_check_prints_them_before_it_runs_the_check(self):
        session = Session("linux_viewer", mock.sentinel.toolchain)
        printed = io.StringIO()
        with mock.patch.object(builds, "build"), mock.patch.object(builds, "tidy_window"), \
                mock.patch.object(builds, "check_refusals"), \
                mock.patch.object(builds, "check_frames", return_value="held"), \
                mock.patch.object(builds, "sdl_version", return_value="9.9.9"), \
                mock.patch.object(builds, "imgui_version", return_value="8.8"), \
                contextlib.redirect_stdout(printed):
            self.assertEqual(builds.prove_window(session), "held")
        self.assertIn("built: SDL 9.9.9, Dear ImGui 8.8", printed.getvalue())


def run_dev(*arguments: str) -> tuple[int, list[str]]:
    done = subprocess.run([sys.executable, "-B", str(SCRIPTS / "dev.py"), *arguments], cwd=REPOSITORY,
                          capture_output=True, text=True, check=False)
    return done.returncode, done.stdout.splitlines()


class OperationRefusalTest(unittest.TestCase):
    @posix_only("the gate is Windows's")
    def test_the_gate_is_refused_by_name_and_says_where_it_runs(self):
        code, lines = run_dev("gate")
        self.assertEqual((code, lines[-1]), (2, "gate: INCOMPLETE"))
        self.assertTrue([line for line in lines if "refused:" in line and "the gate runs on Windows with WSL" in line])

    @posix_only("the gate is Windows's")
    def test_the_gate_is_refused_with_no_toolchain_resolved(self):
        with mock.patch.object(toolchains, "resolve", side_effect=AssertionError("resolved")), \
                self.assertRaisesRegex(Refusal, "the gate runs on Windows with WSL"):
            dev.dispatch("gate", [])

    @windows_only("provision is this Linux workspace's")
    def test_provision_is_refused_on_windows_by_name(self):
        code, lines = run_dev("provision")
        self.assertEqual((code, lines[-1]), (2, "provision: INCOMPLETE"))

    @posix_only("provision is this host's")
    def test_provision_takes_no_argument_and_resolves_no_toolchain_first(self):
        with self.assertRaisesRegex(Refusal, "provision does not take a"):
            dev.dispatch("provision", ["a"])
        with mock.patch.object(toolchains, "resolve", side_effect=AssertionError("resolved")), \
                mock.patch.object(provision, "run") as run:
            self.assertEqual(dev.dispatch("provision", []), Verdict.PASS)
        run.assert_called_once_with()


if __name__ == "__main__":
    unittest.main()
