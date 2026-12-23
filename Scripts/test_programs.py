"""Tests for running a program, and Git. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import contextlib
import os
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from collections.abc import Callable, Iterator
from pathlib import Path
from unittest import mock

import hosts
import programs
from programs import Refusal
from test_support import ScratchDirectory, junction, posix_only, windows_only
from toolchains import REPOSITORY

if hosts.IS_WINDOWS:
    import windows_api

LIMIT_SECONDS = 4  # the program's, within which its grandchild has to have started
GRANDCHILD_SECONDS = 8  # past the limit, so that a grandchild that was stopped never gets this far
LOOK_SECONDS = 14  # past a surviving grandchild's end, so that its marker would be there


def sleeper(seconds: int) -> list[str]:
    return [sys.executable, "-B", "-c", f"import time; time.sleep({seconds})"]


def run_and_stream(command: list[str], **keywords: float) -> Iterator[tuple[str, object]]:
    """Each way of running a program, by name, as a call to make."""
    yield "run", lambda: programs.run(command, os.environ, **keywords)
    yield "stream", lambda: programs.stream(command, os.environ, REPOSITORY, **keywords)


def became(condition: Callable[[], bool]) -> bool:
    """Whether the condition comes to hold, looked at until the look limit."""
    deadline = time.monotonic() + LOOK_SECONDS
    while not condition():
        if time.monotonic() >= deadline:
            return False
        time.sleep(0.05)
    return True


@contextlib.contextmanager
def recorded_programs() -> Iterator[list[subprocess.Popen]]:
    """Every program started while this holds."""
    started: list[subprocess.Popen] = []

    class Recorded(subprocess.Popen):
        def __init__(self, *arguments, **keywords):
            super().__init__(*arguments, **keywords)
            started.append(self)

    with mock.patch.object(subprocess, "Popen", Recorded):
        yield started


class BareEnvironmentTest(unittest.TestCase):
    @posix_only("this host's four variables")
    def test_this_host_holds_only_its_four_variables_and_none_of_the_caller_s(self):
        with mock.patch.dict(os.environ, {"PATH": "/hostile", "HOME": "/hostile", "TMPDIR": "/hostile"}):
            bare = programs.bare_environment()
        home = hosts.host_api.profile_directory()
        toolchain_bin = home / ".local/share/skeleton-solver/toolchain/bin"
        self.assertEqual(bare, {"PATH": f"{toolchain_bin}:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin",
                                "LANG": "C.UTF-8", "TMPDIR": "/tmp", "HOME": str(home)})

    @windows_only("Windows's variables")
    def test_holds_only_the_named_variables(self):
        bare = programs.bare_environment()
        self.assertEqual(set(bare), {"SystemRoot", "windir", "SystemDrive", "ComSpec", "PATH", "ProgramFiles",
                                     "ProgramFiles(x86)", "ProgramW6432", "TEMP", "TMP", "PROCESSOR_ARCHITECTURE",
                                     "NUMBER_OF_PROCESSORS"})
        self.assertEqual(bare["PATH"], str(hosts.host_api.SYSTEM32))


class RunningTest(unittest.TestCase):
    def test_a_program_that_fails_is_refused_with_what_it_said(self):
        command = ([hosts.host_api.SYSTEM32 / "cmd.exe", "/d", "/c", "echo broken>&2 & exit /b 3"] if hosts.IS_WINDOWS
                   else ["/bin/sh", "-c", "echo broken >&2; exit 3"])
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

    def test_a_timeout_stops_a_grandchild_whose_parent_has_ended(self):
        with tempfile.TemporaryDirectory() as folder:
            begun, survived = Path(folder) / "begun", Path(folder) / "survived"
            grandchild = (f"import pathlib, time; pathlib.Path({str(begun)!r}).touch(); "
                          f"time.sleep({GRANDCHILD_SECONDS}); pathlib.Path({str(survived)!r}).touch()")
            child = f"import subprocess, sys; subprocess.Popen([sys.executable, '-c', {grandchild!r}])"
            parent = (f"import subprocess, sys, time; subprocess.run([sys.executable, '-c', {child!r}]); "
                      "time.sleep(60)")
            started = time.perf_counter()
            with self.assertRaises(programs.Timeout):
                programs.run([sys.executable, "-B", "-c", parent], os.environ, seconds=LIMIT_SECONDS)
            self.assertTrue(begun.exists())
            time.sleep(max(0.0, started + LOOK_SECONDS - time.perf_counter()))
            self.assertFalse(survived.exists())

    def ended_caller_leaves_no_program(self, end: Callable[[subprocess.Popen], None],
                                       call: str = "programs.run([sys.executable, '-c', sys.argv[2]], os.environ, "
                                                   "kill_on_close=True)") -> None:
        with tempfile.TemporaryDirectory() as folder:
            told = Path(folder) / "pid"
            program = (f"import os, pathlib, time; pathlib.Path({str(told)!r}).write_text(str(os.getpid())); "
                       "time.sleep(60)")
            caller = f"import os, sys; sys.path.insert(0, sys.argv[1]); import programs; {call}"
            command = [sys.executable, "-B", "-c", caller, str(REPOSITORY / "Scripts"), program]
            running = subprocess.Popen(command)
            try:
                self.assertTrue(became(lambda: told.is_file() and told.read_text() != ""))
                process = int(told.read_text())
                self.assertIsNotNone(hosts.host_api.creation_time(process))
            finally:
                end(running)
                running.wait()
            self.assertTrue(became(lambda: hosts.host_api.creation_time(process) is None))

    def test_a_killed_caller_leaves_no_program_of_a_kill_on_close_run(self):
        self.ended_caller_leaves_no_program(subprocess.Popen.kill)

    @posix_only("the signal that ends a process here, which no handler answers")
    def test_a_terminated_caller_leaves_no_program_of_a_kill_on_close_run(self):
        self.ended_caller_leaves_no_program(subprocess.Popen.terminate)

    @posix_only("a session off the terminal: its caller's end reaches it through the watcher alone")
    def test_a_caller_ended_by_any_signal_leaves_no_program_of_a_stage_or_a_stream(self):
        """A stage has no `kill_on_close`, as its helpers outlive it on Windows, and stops with its caller here."""
        streamed = "programs.stream([sys.executable, '-c', sys.argv[2]], os.environ, '/')"
        ran = "programs.run([sys.executable, '-c', sys.argv[2]], os.environ)"
        hung_up = (lambda caller: caller.send_signal(signal.SIGHUP))
        for call, end in ((ran, subprocess.Popen.kill), (ran, subprocess.Popen.terminate), (ran, hung_up),
                          (streamed, subprocess.Popen.terminate)):
            with self.subTest(call=call, end=end):
                self.ended_caller_leaves_no_program(end, call)

    @posix_only("a tree here is a session off the terminal, so Ctrl-C reaches this process alone")
    def test_an_interrupt_during_parallel_runs_stops_them_and_starts_none_of_the_rest(self):
        with tempfile.TemporaryDirectory() as folder:
            begun = Path(folder)
            program = f"import os, pathlib, time; pathlib.Path({str(begun)!r}, str(os.getpid())).touch(); time.sleep(60)"
            caller = ("import os, sys; sys.path.insert(0, sys.argv[1]); import programs; "
                      "programs.parallel_map(lambda _: programs.run([sys.executable, '-c', sys.argv[2]], os.environ), "
                      "range(4 * os.cpu_count()))")
            running = subprocess.Popen([sys.executable, "-B", "-c", caller, str(REPOSITORY / "Scripts"), program],
                                       stderr=subprocess.DEVNULL)
            try:
                self.assertTrue(became(lambda: len(list(begun.iterdir())) >= 1))
                time.sleep(1)
                started = time.perf_counter()
                running.send_signal(signal.SIGINT)
                running.wait(timeout=20)
                self.assertLess(time.perf_counter() - started, 10)
            finally:
                running.kill()
                running.wait()
            for name in (each.name for each in begun.iterdir()):
                self.assertTrue(became(lambda: hosts.host_api.creation_time(int(name)) is None), name)
            self.assertLessEqual(len(list(begun.iterdir())), 2 * os.cpu_count())

    @windows_only("a job object's limit")
    def test_a_job_that_cannot_be_given_its_limit_is_refused_before_its_program_starts(self):
        with mock.patch.object(windows_api.KERNEL32, "SetInformationJobObject", return_value=0), \
                recorded_programs() as started, self.assertRaisesRegex(Refusal, "could not run"):
            programs.run(sleeper(0), os.environ, kill_on_close=True)
        self.assertEqual(started, [])

    def test_a_run_that_ends_leaves_running_what_its_program_left_behind(self):
        helper = "import time; time.sleep(60)"
        program = (f"import subprocess, sys; null = subprocess.DEVNULL; "
                   f"print(subprocess.Popen([sys.executable, '-c', {helper!r}], stdin=null, stdout=null, "
                   "stderr=null).pid)")
        done = programs.run([sys.executable, "-B", "-c", program], os.environ)
        left = int(done.stdout)
        try:
            time.sleep(1)  # a job that stops what it holds does so as it closes, not at once
            self.assertIsNotNone(hosts.host_api.creation_time(left))
        finally:
            with contextlib.suppress(OSError):
                os.kill(left, signal.SIGTERM)

    def test_the_wait_after_the_stop_is_bounded(self):
        for name, call in run_and_stream(sleeper(12), seconds=1):
            with self.subTest(name):
                started = time.perf_counter()
                with mock.patch.object(hosts.host_api, "stop_job"), \
                        mock.patch.object(programs, "STOP_SECONDS", 1), self.assertRaises(programs.Timeout):
                    call()
                self.assertLess(time.perf_counter() - started, 8)

    def test_an_interrupted_wait_leaves_no_program_running(self):
        for (name, call), method in zip(run_and_stream(sleeper(60)), ("communicate", "wait")):
            with self.subTest(name):
                real, interrupted = getattr(subprocess.Popen, method), []

                def interrupt_once(process, *arguments, **keywords):
                    if not interrupted:
                        interrupted.append(process)
                        raise KeyboardInterrupt
                    return real(process, *arguments, **keywords)

                with mock.patch.object(subprocess.Popen, method, interrupt_once), \
                        self.assertRaises(KeyboardInterrupt):
                    call()
                self.assertIsNotNone(interrupted[0].poll())

    @windows_only("only a job object can refuse to hold a program")
    def test_a_program_the_job_cannot_hold_is_killed_and_refused(self):
        cases = ((windows_api.KERNEL32, "AssignProcessToJobObject", 0), (windows_api.NTDLL, "NtResumeProcess", -1))
        for library, name, failure in cases:
            with self.subTest(name):
                with recorded_programs() as started, mock.patch.object(library, name, return_value=failure), \
                        self.assertRaisesRegex(Refusal, "could not run"):
                    programs.run(sleeper(60), os.environ)
                started[0].wait(timeout=10)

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
        environment = programs.with_git({"PATH": "first"})
        self.assertEqual(environment["PATH"], f"first{os.pathsep}{hosts.host_api.GIT.parent}")


class ReachTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        (self.root / "root").mkdir()
        (self.root / "rootless").mkdir()

    def test_a_root_holds_itself_and_what_is_under_it(self):
        root = self.root / "root"
        self.assertTrue(programs.is_inside(root, [root]))
        if hosts.IS_WINDOWS:
            self.assertTrue(programs.is_inside(str(root).upper() + "\\deeper\\file", [root]))
        else:
            self.assertTrue(programs.is_inside(root / "deeper" / "file", [root]))
            self.assertFalse(programs.is_inside(str(root).upper() + "/file", [root]))
        self.assertFalse(programs.is_inside(self.root / "rootless", [root]))
        self.assertFalse(programs.is_inside(root / ".." / "rootless", [root]))

    def test_a_path_spelt_outside_every_root_is_never_resolved(self):
        outside = self.root / "rootless" / "tool.exe"
        with mock.patch.object(programs.os.path, "realpath", wraps=os.path.realpath) as resolve:
            self.assertFalse(programs.is_inside(outside, [self.root / "root"]))
        self.assertNotIn(mock.call(outside), resolve.call_args_list)

    @windows_only("8.3 names are Windows's")
    def test_a_root_spelt_in_8_3_names_holds_what_it_holds_under_its_long_names(self):
        for path in (r"C:\PROGRA~1\Git\cmd\git.exe", r"c:\progra~1\git\cmd\git.exe"):
            with self.subTest(path=path):
                self.assertTrue(programs.is_inside(path, [hosts.host_api.GIT_ROOT]))
        self.assertFalse(programs.is_inside(r"C:\PROGRA~1\nodejs\node.exe", [hosts.host_api.GIT_ROOT]))

    @posix_only("a symbolic link is what leads out here")
    def test_a_symbolic_link_is_followed(self):
        root = self.root / "root"
        (root / "link").symlink_to(self.root / "rootless")
        self.assertFalse(programs.is_inside(root / "link" / "tool", [root]))

    @windows_only("a junction is Windows's")
    def test_a_junction_is_followed(self):
        root = self.root / "root"
        with junction(root / "link", self.root / "rootless") as link:
            self.assertFalse(programs.is_inside(link / "tool.exe", [root]))

    def test_a_tool_that_is_absent_or_outside_the_roots(self):
        with self.assertRaisesRegex(Refusal, "no such tool"):
            programs.require_tool(self.root / "clang.exe", [self.root])
        with self.assertRaisesRegex(Refusal, "outside the allowed roots"):
            programs.require_tool(hosts.host_api.GIT, [Path(self.root)])


if __name__ == "__main__":
    unittest.main()
