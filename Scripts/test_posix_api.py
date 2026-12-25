"""Tests for the POSIX twin: the session that holds a program's tree, and what stops it. `python Scripts/dev.py tooling`
runs them."""

from __future__ import annotations

import errno
import os
import signal
import subprocess
import sys
import threading
import time
import unittest
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from unittest import mock

import hosts
from test_support import ScratchDirectory, posix_only

posix_api = hosts.host_api
LOOK_SECONDS = 10
# It starts a child in a process group of its own, as Ninja starts each job, and says the child's id.
GROUP_LEAVER = """
import os, pathlib, subprocess, sys, time
child = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"], process_group=0)
pathlib.Path(sys.argv[1]).write_text(str(child.pid))
time.sleep(60)
"""


def became_gone(process: int) -> bool:
    deadline = time.monotonic() + LOOK_SECONDS
    while posix_api.creation_time(process) is not None:
        if time.monotonic() >= deadline:
            return False
        time.sleep(0.02)
    return True


def told_process(told: Path) -> int:
    deadline = time.monotonic() + LOOK_SECONDS
    while not (told.is_file() and told.read_text()):
        if time.monotonic() >= deadline:
            raise AssertionError(f"nothing was told at {told}")
        time.sleep(0.02)
    return int(told.read_text())


@posix_only("the process tree of this host")
class PosixApiTest(ScratchDirectory):
    def started(self, job: posix_api.Job, program: str, *arguments: str) -> subprocess.Popen[bytes]:
        process = subprocess.Popen([sys.executable, "-c", program, *arguments], **posix_api.START_OPTIONS)
        self.addCleanup(process.wait)
        self.addCleanup(process.kill)
        posix_api.start_in_job(job, process)
        return process

    def test_the_start_time_is_field_22_and_the_session_field_6_whatever_the_command_name_holds(self):
        fields = " ".join(str(number) for number in range(7, 22))
        record = f"1 (a) b (c)) S 4 5 654321 {fields} 987654 rest"
        with mock.patch.object(Path, "read_text", return_value=record):
            self.assertEqual(posix_api.creation_time(1), 987654)
            self.assertEqual(posix_api.process_record(1).session, 654321)

    def test_a_process_that_ended_and_is_not_reaped_has_none(self):
        process = subprocess.Popen([sys.executable, "-c", ""])
        self.assertTrue(became_gone(process.pid))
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
            self.started(job, parent).wait(timeout=30)
            left = told_process(told)
            self.assertIsNotNone(posix_api.creation_time(left))
            posix_api.stop_job(job)
        self.assertTrue(became_gone(left))

    def test_a_stop_reaches_a_program_in_a_process_group_of_its_own_as_ninja_s_jobs_are(self):
        told = self.root / "pid"
        with posix_api.job_object(False) as job:
            process = self.started(job, GROUP_LEAVER, str(told))
            member = told_process(told)
            self.assertNotEqual(os.getpgid(member), process.pid)
            posix_api.stop_job(job)
        self.assertTrue(became_gone(member))

    def test_a_stop_reaches_a_job_of_a_real_ninja(self):
        told = self.root / "job"
        self.write("build.ninja", f'rule r\n  command = sh -c "echo $$$$ > {told}; exec sleep 60"\nbuild out: r\n')
        with posix_api.job_object(False) as job:
            process = subprocess.Popen(["/usr/bin/ninja"], cwd=self.root, stdout=subprocess.DEVNULL,
                                       **posix_api.START_OPTIONS)
            self.addCleanup(process.wait)
            self.addCleanup(process.kill)
            posix_api.start_in_job(job, process)
            member = told_process(told)
            self.assertNotEqual(os.getpgid(member), process.pid)
            posix_api.stop_job(job)
        self.assertTrue(became_gone(member))

    def test_stopping_a_job_with_nothing_left_or_nothing_started_is_no_error(self):
        with posix_api.job_object(True) as job:
            posix_api.stop_job(job)
        with posix_api.job_object(True) as job:
            self.started(job, "").wait()

    def test_kill_on_close_stops_the_tree_as_the_block_ends(self):
        with posix_api.job_object(True) as job:
            process = self.started(job, "import time; time.sleep(60)")
        self.assertEqual(process.wait(timeout=10), -9)

    def test_a_later_process_with_the_leader_s_id_is_never_signalled(self):
        """The leader's id gone to another process: another start time, whether or not it leads a session of its own."""
        other = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"], **posix_api.START_OPTIONS)
        self.addCleanup(other.wait)
        self.addCleanup(other.kill)
        found = posix_api.process_record(other.pid)
        ended = posix_api.Job(leader=posix_api.Leader(other.pid, found.started - 1))
        with mock.patch.object(signal, "pidfd_send_signal", side_effect=AssertionError("signalled")):
            posix_api.stop_job(ended)
        self.assertIsNone(other.poll())

    def test_no_process_group_is_ever_signalled(self):
        with mock.patch.object(os, "killpg") as killpg:
            with posix_api.job_object(True) as job:
                process = self.started(job, "import time; time.sleep(60)")
                self.assertIsNone(process.poll())
            self.assertEqual(process.wait(timeout=10), -9)
        killpg.assert_not_called()

    def test_a_member_whose_id_went_out_of_its_session_since_the_walk_is_not_signalled(self):
        other = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"], **posix_api.START_OPTIONS)
        self.addCleanup(other.wait)
        self.addCleanup(other.kill)
        found = posix_api.process_record(other.pid)
        walked = found._replace(session=found.session + 1)
        with mock.patch.object(signal, "pidfd_send_signal", side_effect=AssertionError("signalled")):
            posix_api.stop_member(walked)

    def test_a_member_that_cannot_be_signalled_raises_nothing_so_that_the_next_walk_tries_again(self):
        for patched, name, error in ((os, "pidfd_open", errno.EMFILE), (signal, "pidfd_send_signal", errno.EPERM)):
            with self.subTest(name=name), mock.patch.object(patched, name, side_effect=OSError(error, name)):
                posix_api.stop_member(posix_api.process_record(os.getpid()))

    def test_a_session_that_outlasts_the_walks_is_reported_to_whoever_stopped_it(self):
        with posix_api.job_object(False) as job:
            process = self.started(job, "import time; time.sleep(60)")
            with mock.patch.object(posix_api, "stop_member"), mock.patch.object(posix_api, "STOP_PASSES", 2), \
                    self.assertRaisesRegex(OSError, f"the session of process {process.pid} still runs after 2 walks"):
                posix_api.stop_job(job)

    def test_leaving_a_kill_on_close_block_reports_a_session_that_outlasts_the_walks(self):
        with mock.patch.object(posix_api, "stop_member"), mock.patch.object(posix_api, "STOP_PASSES", 2), \
                self.assertRaisesRegex(OSError, "still runs after 2 walks"), posix_api.job_object(True) as job:
            self.started(job, "import time; time.sleep(60)")

    def test_an_interrupt_stops_what_runs_and_a_program_started_after_it_at_once(self):
        with mock.patch.object(posix_api, "STATE", posix_api.WatcherState(threading.Lock(), None)):
            with posix_api.job_object(False) as job:
                running = self.started(job, "import time; time.sleep(60)")
                with ThreadPoolExecutor(1) as pool:
                    posix_api.stop_on_interrupt(pool)
                self.assertEqual(running.wait(timeout=10), -9)
            with posix_api.job_object(False) as job:
                late = self.started(job, "import time; time.sleep(60)")
            self.assertEqual(late.wait(timeout=10), -9)

    def test_the_lint_lock_stands_under_the_account_s_home_beside_the_toolchain(self):
        self.assertEqual(posix_api.LOCK_FOLDER, Path(".local/share/skeleton-solver/lint"))

    def test_the_other_api_s_name_for_a_short_name_is_the_component_and_a_path_is_its_own_spelling(self):
        self.assertEqual(posix_api.short_name(Path("/a/b")), "b")
        self.assertEqual(posix_api.linux_path(Path("/a/b")), "/a/b")

    def test_node_stands_where_this_host_s_constant_says_inside_its_own_root(self):
        self.assertTrue(posix_api.NODE.is_file())
        self.assertTrue(posix_api.NODE.is_relative_to(posix_api.NODE_ROOT))


@posix_only("the watcher of this host")
class WatcherTest(unittest.TestCase):
    def sleeper(self) -> subprocess.Popen[bytes]:
        process = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"], **posix_api.START_OPTIONS)
        self.addCleanup(process.wait)
        self.addCleanup(process.kill)
        return process

    def line(self, word: str, process: subprocess.Popen[bytes]) -> bytes:
        return f"{word} {process.pid} {posix_api.process_record(process.pid).started}\n".encode()

    def test_what_the_lines_still_hold_at_their_end_is_stopped_and_what_they_forgot_is_not(self):
        held, forgotten = self.sleeper(), self.sleeper()
        posix_api.watch(iter([self.line("watch", held), self.line("watch", forgotten), self.line("forget", forgotten)]))
        self.assertEqual(held.wait(timeout=10), -9)
        self.assertIsNone(forgotten.poll())

    def test_a_word_that_is_neither_forgets_nothing(self):
        held = self.sleeper()
        posix_api.watch(iter([self.line("watch", held), self.line("other", held)]))
        self.assertEqual(held.wait(timeout=10), -9)

    def test_a_session_that_cannot_be_stopped_leaves_the_watcher_stopping_the_rest(self):
        first, second = self.sleeper(), self.sleeper()
        with mock.patch.object(posix_api, "stop_session", side_effect=[OSError("still runs"), None]) as stop:
            posix_api.watch(iter([self.line("watch", first), self.line("watch", second)]))
        self.assertEqual(stop.call_count, 2)


if __name__ == "__main__":
    unittest.main()
