"""Tests for where a Linux preset's stages run on this host. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import os
import subprocess
from pathlib import Path
from unittest import mock

import builds
import hosts
import programs
import sessions
import toolchains
from programs import Refusal
from sessions import Session
from test_support import ScratchDirectory, accept_every_tool, posix_only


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
        self.assertEqual(environment["HOME"], str(hosts.host_api.profile_directory()))

    def test_the_provisioned_bin_comes_before_the_host_s_on_the_search_path(self):
        _, environment = self.ran(["cmake"], {})
        self.assertEqual(environment["PATH"].split(":")[0], f"{hosts.LINUX_SIDE.root}/bin")

    def test_a_program_given_absolutely_inside_a_root_keeps_its_path(self):
        command, _ = self.ran(["/usr/bin/env", "a"], {})
        self.assertEqual(command, ["/usr/bin/env", "a"])

    def test_a_program_given_absolutely_outside_every_root_is_refused(self):
        tool = self.write("tool", "")
        with self.assertRaisesRegex(Refusal, f"outside the allowed roots, not opened: {tool}"):
            sessions.run_linux([str(tool)], {})

    def test_a_program_this_repository_built_is_inside_a_root(self):
        tool = self.write("tool", "")
        with mock.patch.object(toolchains, "REPOSITORY", self.root):
            self.assertEqual(sessions.host_tool(str(tool)), str(tool))

    def test_a_program_the_host_does_not_give_is_refused_by_name(self):
        with self.assertRaisesRegex(Refusal, "no such tool: /usr/bin/no-such-tool-here"):
            sessions.run_linux(["no-such-tool-here"], {})

    def test_a_stage_past_its_limit_fails(self):
        with mock.patch.object(programs, "run", side_effect=programs.Timeout("ran past")), \
                self.assertRaises(sessions.BuildFailure):
            sessions.run_linux(["/usr/bin/true"], {})

    def test_cmake_is_given_the_compilers_roots_and_the_toolchain_s(self):
        given = builds.cmake_variables(Session("linux_gcc", mock.sentinel.toolchain))
        root = hosts.LINUX_SIDE.root
        self.assertEqual(given, {toolchains.LLVM_VARIABLE: root, toolchains.GCC_VARIABLE: f"{root}/bin",
                                 "SKELETON_SOLVER_TOOLCHAIN": root})

    def test_only_the_window_s_three_variables_are_taken_from_the_caller(self):
        caller = {"DISPLAY": ":9", "XAUTHORITY": "/x", "XDG_RUNTIME_DIR": "/r", "OTHER": "no"}
        with mock.patch.dict(os.environ, caller):
            self.assertEqual(sessions.window_variables(),
                             {"DISPLAY": ":9", "XAUTHORITY": "/x", "XDG_RUNTIME_DIR": "/r"})

    def test_a_window_variable_the_caller_lacks_is_left_out(self):
        with mock.patch.dict(os.environ, {"DISPLAY": ":9"}):
            os.environ.pop("XAUTHORITY", None)
            self.assertNotIn("XAUTHORITY", sessions.window_variables())

    def test_a_built_program_alone_gets_what_it_is_given(self):
        accept_every_tool(self)
        session = Session("linux_gcc", mock.sentinel.toolchain)
        with mock.patch.object(programs, "run", return_value=done_with()) as run:
            builds.run_built(session, Path("/a/program"), "x")
            self.assertNotIn("DISPLAY", run.call_args.args[1])
            builds.run_built(session, Path("/a/program"), "x", variables={"DISPLAY": ":9"})
            self.assertEqual(run.call_args.args[1]["DISPLAY"], ":9")

    def test_the_frame_check_keeps_the_window_variables(self):
        accept_every_tool(self)
        session = Session("linux_viewer", mock.sentinel.toolchain)
        image = self.write("frame.png", "png")
        case = mock.Mock(path="a.case")
        with mock.patch.object(builds, "find_target", return_value=Path("/a/check")), \
                mock.patch.dict(os.environ, {"DISPLAY": ":9"}), \
                mock.patch.object(programs, "run", return_value=done_with()) as run:
            builds.run_frame_check(session, case, image)
        self.assertEqual(run.call_args.args[1]["DISPLAY"], ":9")
