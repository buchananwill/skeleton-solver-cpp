"""Tests for the per-user lock on lint's clang stage (lint decisions 86 to 93). `python Scripts/dev.py tooling`
runs them.

Each patches the lock's folder and its wait in process, so that none uses the real folder and none waits on a real run.
A stub process holds a lock in another process, as another lint run would; the waiter looks at the lock, and its first
look at the record releases the stub, so that no test depends on how long anything takes.
"""

from __future__ import annotations

import contextlib
import io
import json
import os
import subprocess
import sys
import tempfile
import unittest
from collections.abc import Callable
from pathlib import Path
from typing import TypeVar
from unittest import mock

import dev
import gate_checks
import lint
import lint_files
import lint_lock
import lint_proof
import lint_samples
import lint_source
import lint_targets
import lint_text_rules
import lint_tidy
import programs
from hosts import IS_WINDOWS
from hosts import host_api
from programs import Refusal
from test_support import commit_all, resolved_toolchain, ScratchDirectory, ScratchRepository, standard_targets, posix_only, windows_only
from lint_targets import TARGETS
from toolchain_layout import LINT_LOCK_FOLDER
from toolchains import REPOSITORY, Verdict

if IS_WINDOWS:
    import windows_api

Result = TypeVar("Result")
SCRIPTS = Path(__file__).resolve().parent
STUB_ROOT = "stubroot"
WAIT_SECONDS = 30.0  # well past any test, which refuses sooner or is released by its first look
RETRY_SECONDS = 0.05
ENDED_EXIT = 259 if IS_WINDOWS else 3  # on Windows, STILL_ACTIVE: an ended process that a test of exit codes would miss
HELD_LINE = "waiting for clang: held by "
NO_RECORD = "a run with no current record"

# Each takes the lock as a lint run does, says so, and holds it until its standard input has a line or closes.
RECORDING_STUB = """
import sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
import lint_lock
lint_lock.LOCK_FOLDER = Path(sys.argv[2])
with lint_lock.held(Path(sys.argv[3])):
    print("held", flush=True)
    sys.stdin.readline()
"""
# It takes the lock and records nothing, as a run does that was killed after the record was emptied.
BARE_STUB = """
import sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
from hosts import host_api
folder = Path(sys.argv[2])
folder.mkdir(parents=True, exist_ok=True)
with (folder / "lint.lock").open("a+b") as handle:
    host_api.take_lock(handle)
    print("held", flush=True)
    sys.stdin.readline()
"""


READ_HOLDER = lint_lock.read_holder


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = resolved_toolchain()


def captured(action: Callable[[], Result]) -> tuple[Result, list[str]]:
    """What the action returns and the lines it prints; the stream can be reconfigured, as the real one is."""
    stream = io.TextIOWrapper(io.BytesIO(), encoding="utf-8")
    with contextlib.redirect_stdout(stream):
        result = action()
    stream.flush()
    return result, stream.buffer.getvalue().decode().splitlines()


class LockTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.folder = Path(directory.name) / "lock"
        self.releasing: subprocess.Popen[str] | None = None
        for name, value in (("LOCK_FOLDER", self.folder), ("WAIT_SECONDS", WAIT_SECONDS),
                            ("RETRY_SECONDS", RETRY_SECONDS), ("read_holder", self.look_then_release)):
            patcher = mock.patch.object(lint_lock, name, value)
            patcher.start()
            self.addCleanup(patcher.stop)

    def look_then_release(self, folder: Path) -> lint_lock.Holder | None:
        """A waiter's look at the record, after which the stub it is set to release lets go."""
        holder = READ_HOLDER(folder)
        if self.releasing is not None:
            with contextlib.suppress(OSError):
                self.releasing.stdin.write("\n")
                self.releasing.stdin.flush()
            self.assertEqual(self.releasing.wait(timeout=WAIT_SECONDS), 0)
            self.releasing = None
        return holder

    def stub(self, code: str) -> subprocess.Popen[str]:
        """A process holding the lock, once it has said so."""
        process = subprocess.Popen([sys.executable, "-I", "-c", code, str(SCRIPTS), str(self.folder), STUB_ROOT],
                                   stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        self.addCleanup(self.end, process)
        self.assertEqual(process.stdout.readline().strip(), "held")
        return process

    @staticmethod
    def end(process: subprocess.Popen[str]) -> None:
        process.kill()
        process.wait()
        for stream in (process.stdin, process.stdout):
            if stream is None:
                continue
            with contextlib.suppress(OSError):
                stream.close()

    def is_free(self) -> bool:
        with (self.folder / lint_lock.LOCK_FILE).open("a+b") as handle:
            try:
                host_api.take_lock(handle)
            except OSError:
                return False
            return True

    def record(self) -> bytes:
        return (self.folder / lint_lock.RECORD_FILE).read_bytes()

    def hold_and_release(self) -> list[str]:
        def take() -> None:
            with lint_lock.held(self.root / "waiter"):
                pass

        return captured(take)[1]


class HeldTest(LockTest):
    def test_a_free_lock_prints_nothing_names_the_run_while_held_and_is_empty_and_free_after(self):
        def inside() -> lint_lock.Holder | None:
            with lint_lock.held(self.root):
                return lint_lock.read_holder(self.folder)

        holder, lines = captured(inside)
        self.assertEqual(lines, [])
        self.assertEqual((holder.process, holder.root), (os.getpid(), str(self.root)))
        self.assertEqual(holder.created, host_api.creation_time(os.getpid()))
        self.assertEqual(self.record(), b"")
        self.assertTrue(self.is_free())

    def test_the_record_is_emptied_and_the_lock_freed_when_the_block_raises(self):
        with self.assertRaises(KeyError), lint_lock.held(self.root):
            self.assertNotEqual(self.record(), b"")
            raise KeyError
        self.assertEqual(self.record(), b"")
        self.assertTrue(self.is_free())

    def test_a_profile_lookup_failure_refuses_acquisition_wherever_the_folder_points(self):
        with (mock.patch.object(host_api, "profile_directory", side_effect=OSError("lookup failed")),
              self.assertRaisesRegex(Refusal, "lookup failed"), lint_lock.held(self.root)):
            self.fail("the block ran")

    def test_a_running_process_has_a_creation_time_and_an_unused_id_has_none(self):
        self.assertGreater(host_api.creation_time(os.getpid()), 0)
        self.assertIsNone(host_api.creation_time(0x7FFFFFF0))

    def test_the_lock_is_unlocked_before_its_file_is_closed(self):
        calls: list[str] = []
        take, free = host_api.take_lock, host_api.free_lock

        def took(handle):
            calls.append("take")
            take(handle)

        def freed(handle):
            calls.append(f"free, {'closed' if handle.closed else 'open'}")
            free(handle)

        with mock.patch.object(host_api, "take_lock", took), mock.patch.object(host_api, "free_lock", freed), \
                lint_lock.held(self.root):
            pass
        self.assertEqual(calls, ["take", "free, open"])

    def test_an_unlock_that_fails_leaves_the_block_s_outcome_and_the_close_frees_the_lock(self):
        with mock.patch.object(host_api, "free_lock", side_effect=OSError("unlock failed")), \
                self.assertRaises(KeyError), lint_lock.held(self.root):
            raise KeyError
        self.assertTrue(self.is_free())

    def test_a_second_handle_does_not_take_the_lock_and_takes_it_once_it_is_free(self):
        self.folder.mkdir(parents=True, exist_ok=True)
        path = self.folder / "second"
        with path.open("a+b") as first, path.open("a+b") as second:
            self.assertTrue(lint_lock.try_lock(first))
            self.assertFalse(lint_lock.try_lock(second))
            lint_lock.unlock(first)
            self.assertTrue(lint_lock.try_lock(second))

    def test_any_other_failure_to_take_it_is_a_refusal(self):
        self.folder.mkdir(parents=True, exist_ok=True)
        with (self.folder / "third").open("a+b") as handle, \
                mock.patch.object(host_api, "take_lock", side_effect=OSError(5, "bad")), \
                self.assertRaisesRegex(Refusal, "cannot take the lint lock"):
            lint_lock.try_lock(handle)

    @posix_only("where this host keeps it")
    def test_the_lock_stands_under_the_account_s_home(self):
        self.assertEqual(host_api.LOCK_FOLDER, LINT_LOCK_FOLDER)

    def test_a_record_that_cannot_be_emptied_changes_neither_the_result_nor_what_is_raised(self):
        write_record = lint_lock.write_record

        def failing(folder, holder):
            if holder is None:
                raise Refusal("cannot write the lint holder record")
            write_record(folder, holder)

        with mock.patch.object(lint_lock, "write_record", failing):
            with lint_lock.held(self.root):
                pass
            with self.assertRaises(KeyError), lint_lock.held(self.root):
                raise KeyError
        self.assertTrue(self.is_free())

    def test_unexpected_lock_error_refuses_without_waiting(self):
        with (mock.patch.object(host_api, "take_lock", side_effect=OSError("unexpected")),
              self.assertRaisesRegex(Refusal, "unexpected"), lint_lock.held(self.root)):
            self.fail("the block ran")
        self.assertTrue(self.is_free())

    def test_blocked_record_write_refuses_and_releases(self):
        self.folder.mkdir()
        (self.folder / "holder.txt.new").mkdir()
        with self.assertRaisesRegex(Refusal, "cannot write"), lint_lock.held(self.root):
            self.fail("the block ran")
        self.assertTrue(self.is_free())

    def test_record_rename_succeeds_on_last_attempt(self):
        replace = os.replace
        attempts = []

        def delayed(source, destination):
            attempts.append(destination)
            if len(attempts) < 3:
                raise PermissionError
            replace(source, destination)

        with mock.patch.object(lint_lock, "RECORD_ATTEMPTS", 3), mock.patch.object(os, "replace", delayed):
            with lint_lock.held(self.root):
                self.assertEqual(len(attempts), 3)
                self.assertNotEqual(self.record(), b"")
        self.assertEqual(self.record(), b"")

    def test_exhausted_record_rename_refuses_and_releases(self):
        with (mock.patch.object(lint_lock, "RECORD_ATTEMPTS", 2),
              mock.patch.object(os, "replace", side_effect=PermissionError) as rename,
              self.assertRaisesRegex(Refusal, "cannot write"), lint_lock.held(self.root)):
            self.fail("the block ran")
        self.assertEqual(rename.call_count, 2)
        self.assertTrue(self.is_free())

    def test_a_folder_that_cannot_be_made_is_a_refusal_and_no_run_goes_on_unlocked(self):
        blocker = self.write("plain", "not a folder")
        with mock.patch.object(lint_lock, "LOCK_FOLDER", blocker / "inner"):
            with self.assertRaisesRegex(Refusal, "cannot be opened"), lint_lock.held(self.root):
                self.fail("the block ran")

    def test_a_process_whose_creation_time_cannot_be_read_is_refused_and_lets_go(self):
        with mock.patch.object(host_api, "creation_time", return_value=None):
            with self.assertRaisesRegex(Refusal, "creation time"), lint_lock.held(self.root):
                self.fail("the block ran")
        self.assertTrue(self.is_free())


class WaitTest(LockTest):
    def test_an_inaccessible_record_names_no_holder_and_does_not_refuse(self):
        stub = self.stub(BARE_STUB)
        (self.folder / lint_lock.RECORD_FILE).mkdir()
        self.releasing = stub
        with mock.patch.object(lint_lock, "write_record"):
            self.assertEqual(self.hold_and_release(), [HELD_LINE + NO_RECORD])

    def test_a_read_that_meets_the_holder_s_rename_is_tried_again(self):
        stub = self.stub(RECORDING_STUB)
        read = Path.read_text
        refused = [PermissionError(), PermissionError()]

        def contended(path, *arguments, **keywords):
            if refused:
                raise refused.pop()
            return read(path, *arguments, **keywords)

        with mock.patch.object(Path, "read_text", contended):
            holder = READ_HOLDER(self.folder)
        self.assertEqual((refused, holder.process), ([], stub.pid))

    def test_delayed_wake_refuses_even_when_the_lock_has_become_free(self):
        self.releasing = self.stub(BARE_STUB)
        with mock.patch.object(lint_lock, "time") as clock, self.assertRaisesRegex(Refusal, NO_RECORD):
            clock.monotonic.side_effect = [0, 0, WAIT_SECONDS + 1]
            self.hold_and_release()
        self.assertTrue(self.is_free())

    def test_changes_are_printed_once_and_timeout_names_the_last_holder(self):
        first = lint_lock.Holder(1, 11, "first", "then")
        last = lint_lock.Holder(2, 22, "last", "now")
        output = io.StringIO()
        with (mock.patch.object(lint_lock, "time") as clock,
              mock.patch.object(lint_lock, "try_lock", return_value=False),
              mock.patch.object(lint_lock, "read_holder", side_effect=[first, first, last]),
              contextlib.redirect_stdout(output),
              self.assertRaisesRegex(Refusal, "held by process 2 linting last since now$")):
            clock.monotonic.side_effect = [0, 0, 1, 1, 2, 2, WAIT_SECONDS]
            with lint_lock.held(self.root):
                self.fail("the block ran")
        self.assertEqual(output.getvalue().splitlines(), [HELD_LINE + "process 1 linting first since then",
                                                         HELD_LINE + "process 2 linting last since now"])

    def test_a_waiter_names_the_holder_and_goes_on_when_it_lets_go(self):
        stub = self.stub(RECORDING_STUB)
        self.releasing = stub
        lines = self.hold_and_release()
        self.assertEqual(len(lines), 1)
        named = rf"process {stub.pid} linting {STUB_ROOT} since \d{{4}}-\d\d-\d\dT[\d:]+Z$"
        self.assertRegex(lines[0], f"^{HELD_LINE}{named}")
        self.assertEqual(self.record(), b"")

    def test_a_killed_holders_lock_is_taken_with_no_waiting_line_though_its_record_stands(self):
        stub = self.stub(RECORDING_STUB)
        stub.kill()
        stub.wait()
        self.assertNotEqual(self.record(), b"")
        self.assertIsNone(lint_lock.read_holder(self.folder))
        self.assertEqual(self.hold_and_release(), [])
        self.assertEqual(self.record(), b"")
        self.assertTrue(self.is_free())

    def test_a_record_that_names_no_running_holder_gives_the_line_that_names_none(self):
        ended = subprocess.Popen([sys.executable, "-I", "-c", f"input(); raise SystemExit({ENDED_EXIT})"],
                                 stdin=subprocess.PIPE)
        self.addCleanup(self.end, ended)
        created = host_api.creation_time(ended.pid)
        self.assertIsNotNone(created)
        ended.communicate(b"\n")
        self.assertEqual(ended.returncode, ENDED_EXIT)
        running = host_api.creation_time(os.getpid())
        records = {"empty": "",
                   "null id": lint_lock.Holder(None, 1, "gone", "then"),
                   "null time": lint_lock.Holder(ended.pid, None, "gone", "then"),
                   "wrapped id": lint_lock.Holder(os.getpid() + 2**32, running, "gone", "then"),
                   "bad root": lint_lock.Holder(os.getpid(), running, None, "then"),
                   "bad timestamp": lint_lock.Holder(os.getpid(), running, "gone", "bad\nline"),
                   "an ended process": lint_lock.Holder(ended.pid, created, "gone", "then"),
                   "a reused id": lint_lock.Holder(os.getpid(), running + 1, "gone", "then")}
        for name, record in records.items():
            with self.subTest(record=name):
                stub = self.stub(BARE_STUB)
                text = record if isinstance(record, str) else json.dumps(record._asdict())
                (self.folder / lint_lock.RECORD_FILE).write_text(text, encoding="utf-8")
                self.releasing = stub
                self.assertEqual(self.hold_and_release(), [HELD_LINE + NO_RECORD])

    def test_a_waiter_that_times_out_refuses_naming_the_holder_and_leaves_its_lock_and_record(self):
        stub = self.stub(RECORDING_STUB)
        before = self.record()
        with mock.patch.object(lint_lock, "WAIT_SECONDS", 1.0):
            _, lines = captured(self.refused_by_the_wait)
        self.assertEqual(len(lines), 1)
        self.assertEqual(self.record(), before)
        self.assertIsNone(stub.poll())
        self.assertFalse(self.is_free())

    def refused_by_the_wait(self) -> None:
        with self.assertRaisesRegex(Refusal, rf"^waited 1 s for clang, held by process \d+ linting {STUB_ROOT} since "):
            with lint_lock.held(self.root):
                self.fail("the block ran")


class LintTest(LockTest, ScratchRepository):
    def setUp(self):
        super().setUp()
        self.write("solver/src/a.cpp", "int f();\n")
        for name in ("tidy_findings", "unreached_findings"):
            patcher = mock.patch.object(lint_tidy, name, return_value=[])
            patcher.start()
            self.addCleanup(patcher.stop)

    def test_a_clang_stage_that_waited_returns_the_report_an_unheld_run_gives(self):
        finding = lint_files.Finding("solver/src/a.cpp", 1, "stub-check", "found by the stage")
        lint_tidy.tidy_findings.return_value = [finding]
        stub = self.stub(RECORDING_STUB)
        self.releasing = stub
        report, lines = captured(lambda: lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets()))
        self.assertEqual(report, lint.Report([finding], []))
        self.assertEqual([line.split(" linting ")[0] for line in lines], [f"{HELD_LINE}process {stub.pid}"])

    def test_an_unheld_run_prints_nothing_and_leaves_an_empty_record_and_a_free_lock(self):
        report, lines = captured(lambda: lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets()))
        self.assertEqual((report, lines), (lint.Report([], []), []))
        self.assertEqual(self.record(), b"")
        self.assertTrue(self.is_free())

    def test_a_clang_stage_that_raises_leaves_an_empty_record_and_a_free_lock(self):
        lint_tidy.tidy_findings.side_effect = KeyError
        with self.assertRaises(KeyError):
            lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets())
        self.assertEqual(self.record(), b"")
        self.assertTrue(self.is_free())

    def test_what_a_run_reads_is_what_stands_when_its_wait_ends(self):
        def change() -> None:
            self.write("solver/src/a.cpp", "int  f(); // NOLINT\n")
            self.write("solver/src/added.cpp", "int  g();\n")

        self.releasing = self.stub(RECORDING_STUB)
        look = lint_lock.read_holder

        def change_then_release(folder):
            change()
            return look(folder)

        with mock.patch.object(lint_lock, "read_holder", change_then_release):
            report, _ = captured(lambda: lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets()))
        found = {(finding.path, finding.check) for finding in report.findings}
        self.assertLessEqual({("solver/src/a.cpp", lint.FORMAT_CHECK),
                              ("solver/src/a.cpp", lint_text_rules.SUPPRESSION_CHECK),
                              ("solver/src/added.cpp", lint.FORMAT_CHECK)}, found)

    def test_check_reports_the_tree_under_the_lock_and_runs_its_source_checks_after_letting_go(self):
        self.releasing = self.stub(RECORDING_STUB)
        seen: list[tuple[str, bool, bool]] = []  # each call: whether the wait was over, and the lock held

        def note(name, result):
            def noted(*_arguments):
                seen.append((name, self.releasing is None, not self.is_free()))
                return result

            return noted

        with (mock.patch.object(programs, "report_tree", note("tree", None)),
              mock.patch.object(gate_checks, "source_findings", note("source checks", [])),
              mock.patch.object(dev, "REPOSITORY", self.root), mock.patch.object(dev, "WAIVERS", ())):
            _, lines = captured(lambda: dev.check_operation(TOOLCHAIN, []))
        self.assertEqual(seen, [("tree", True, True), ("source checks", True, False)])
        self.assertEqual([line.split(" linting ")[0].split(" process ")[0] for line in lines],
                         [HELD_LINE.rstrip(), "clang-tidy left to viewer check: 0 files", "waivers: none",
                          "ARM64 target: read 0 of 1 files", "findings: 0"])

    def test_a_path_that_selects_nothing_is_refused_after_the_run_opens(self):
        opened: list[bool] = []
        with self.assertRaisesRegex(Refusal, "no covered C.. file at: nowhere"):
            lint.lint_paths(TOOLCHAIN, self.root, ["nowhere"], [], lambda: opened.append(True),
                            targets=standard_targets())
        self.assertEqual(opened, [True])

    def test_a_head_that_moves_during_the_wait_ends_the_run_incomplete_before_it_reports_anything(self):
        commit_all(self.root)
        self.releasing = self.stub(RECORDING_STUB)
        look = lint_lock.read_holder

        def commit_then_release(folder):
            self.write("solver/src/a.cpp", "int g();\n")
            commit_all(self.root)
            return look(folder)

        with (mock.patch.object(lint_lock, "read_holder", commit_then_release),
              mock.patch.object(dev, "REPOSITORY", self.root), mock.patch.object(dev, "WAIVERS", ())):
            status, lines = captured(lambda: dev.main(["lint"]))
        self.assertEqual(status, Verdict.INCOMPLETE.value)
        self.assertEqual(lines[-2:], ["refused: HEAD moved while the run waited for clang; run it again",
                                      "lint: INCOMPLETE"])
        self.assertFalse([line for line in lines if line.startswith(("waivers:", "findings:"))])
        lint_tidy.tidy_findings.assert_not_called()
        self.assertTrue(self.is_free())

    def test_the_lock_is_held_for_the_clang_passes_and_for_no_other(self):
        self.write("solver/src/b.cpp", "int g();\n")
        events: list[tuple[str, bool]] = []
        held = False

        def noted(name, function):
            def run(*arguments):
                events.append((name, held))
                return function(*arguments)

            return run

        @contextlib.contextmanager
        def lock(_root):
            nonlocal held
            held = True
            yield
            held = False

        with (mock.patch.object(lint, "format_findings", noted("format", lint.format_findings)),
              mock.patch.object(lint_text_rules, "text_findings", noted("text", lint_text_rules.text_findings)),
              mock.patch.object(lint_tidy, "unreached_findings", noted("unreached", lambda *_: [])),
              mock.patch.object(lint_tidy, "tidy_findings", noted("tidy", lambda *_: [])),
              mock.patch.object(lint_lock, "held", lock)):
            lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets())
        self.assertEqual(sorted(events), sorted([("format", False), ("text", False), ("unreached", True),
                                                 ("tidy", True)] * 2))

    def test_a_run_with_no_file_for_clang_takes_no_lock(self):
        self.stub(RECORDING_STUB)
        (self.root / "solver/src/a.cpp").unlink()
        self.write(sorted(lint_files.NOT_LINTED)[0], "int f();\n")
        with mock.patch.object(lint_lock, "WAIT_SECONDS", 0.2):
            report, lines = captured(lambda: lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets()))
        self.assertEqual((report, lines), (lint.Report([], []), []))

    def test_the_window_report_holds_the_lock_for_its_clang_passes(self):
        self.write("demo/viewer/a.cpp", "int f();\n")
        held: list[bool] = []
        for passes in (lint_tidy.unreached_findings, lint_tidy.tidy_findings):
            passes.side_effect = lambda *_: held.append(not self.is_free()) or []
        self.assertEqual(captured(lambda: lint.window_report(TOOLCHAIN, self.root, [])), (lint.Report([], []), []))
        self.assertEqual(held, [True, True])
        self.assertTrue(self.is_free())

    def test_lint_of_window_files_alone_and_a_window_report_with_none_take_no_lock(self):
        self.stub(RECORDING_STUB)
        with mock.patch.object(lint_lock, "WAIT_SECONDS", 0.2):
            self.assertEqual(captured(lambda: lint.window_report(TOOLCHAIN, self.root, [])),
                             (lint.Report([], []), []))
            self.write("demo/viewer/a.cpp", "int f();\n")
            window = [str(self.root / "demo" / "viewer")]
            report, lines = captured(
                lambda: lint.lint_paths(TOOLCHAIN, self.root, window, [], targets=standard_targets()))
        self.assertEqual((report, lines), (lint.Report([], []), []))

    def test_a_head_that_moves_during_a_window_report_s_wait_is_refused_before_clang_runs(self):
        self.write("demo/viewer/a.cpp", "int f();\n")
        commit_all(self.root)
        self.releasing = self.stub(RECORDING_STUB)
        look = lint_lock.read_holder

        def commit_then_release(folder):
            self.write("demo/viewer/a.cpp", "int g();\n")
            commit_all(self.root)
            return look(folder)

        with (mock.patch.object(lint_lock, "read_holder", commit_then_release),
              self.assertRaisesRegex(Refusal, "^HEAD moved while the run waited for clang")):
            captured(lambda: lint.window_report(TOOLCHAIN, self.root, []))
        lint_tidy.tidy_findings.assert_not_called()
        self.assertTrue(self.is_free())

    def test_the_wait_past_its_limit_ends_the_operation_incomplete_with_no_finding(self):
        self.stub(RECORDING_STUB)
        with (mock.patch.object(lint_lock, "WAIT_SECONDS", 1.0), mock.patch.object(dev, "REPOSITORY", self.root),
              mock.patch.object(dev, "WAIVERS", ())):
            status, lines = captured(lambda: dev.main(["lint"]))
        self.assertEqual(status, Verdict.INCOMPLETE.value)
        self.assertEqual(lines[-1], "lint: INCOMPLETE")
        self.assertRegex(lines[-2], rf"^refused: waited 1 s for clang, held by process \d+ linting {STUB_ROOT} since ")
        self.assertFalse([line for line in lines if line.startswith("findings:")])

    def test_the_sample_proof_takes_the_lock_whole(self):
        sample = next(each for each in lint_samples.SAMPLES if each.conforming and not each.needs)
        held: list[tuple[str, bool]] = []

        def noted(name):
            def prove_one(*_arguments):
                held.append((name, not self.is_free()))
                return []

            return prove_one

        with (mock.patch.object(lint_proof, "prove_violating", noted("violating")),
              mock.patch.object(lint_proof, "prove_conforming", noted("conforming"))):
            self.assertEqual(lint_proof.prove(TOOLCHAIN, self.root, [sample]), [])
        self.assertEqual(held, [("violating", True), ("conforming", True)])
        self.stub(RECORDING_STUB)
        with mock.patch.object(lint_lock, "WAIT_SECONDS", 0.2):
            with self.assertRaisesRegex(Refusal, "^waited 0.2 s for clang"):
                captured(lambda: lint_proof.prove(TOOLCHAIN, self.root, []))


class ClangJobTest(ScratchDirectory):
    def test_both_of_lint_s_clang_passes_run_kill_on_close(self):
        self.write("solver/src/a.cpp", "#if 0\nint f();\n#endif\n")
        self.write(lint_files.DEVELOPMENT_FLAGS, (REPOSITORY / lint_files.DEVELOPMENT_FLAGS).read_text("utf-8"))
        ran: list[tuple[str, bool]] = []

        def noted(command, _environment, **keywords):
            ran.append((Path(command[0]).stem, keywords.get("kill_on_close", False)))
            return subprocess.CompletedProcess(command, 0, b"", b"")

        source = lint_source.scan((self.root / "solver/src/a.cpp").read_text("utf-8"))
        job = lint_tidy.Job(TOOLCHAIN, self.root, "solver/src/a.cpp", TARGETS)
        with mock.patch.object(programs, "run", noted):
            lint_tidy.unreached_findings(job, source)
            lint_tidy.tidy_findings(job)
        self.assertEqual(sorted(set(ran)), [("clang++", True), ("clang-tidy", True)])

    def test_the_read_of_each_target_s_macros_runs_kill_on_close(self):
        ran: list[bool] = []

        def noted(command, _environment, **keywords):
            ran.append(keywords.get("kill_on_close", False))
            return subprocess.CompletedProcess(command, 0, b"", b"")

        with mock.patch.object(programs, "run", noted):
            lint_targets.architecture_macros(TOOLCHAIN)
        self.assertEqual(ran, [True] * len(TARGETS))


@windows_only("the Win32 calls themselves")
class WindowsCallsTest(ScratchDirectory):
    def test_the_profile_directory_is_an_existing_absolute_folder(self):
        folder = windows_api.profile_directory()
        self.assertTrue(folder.is_absolute() and folder.is_dir())

    def test_a_profile_directory_that_the_system_does_not_give_is_an_error_and_no_relative_folder(self):
        # Each call that fails is followed by none that does, so that only its own check can raise.
        cases = (("no token", 0, 1), ("no directory", 1, 0))
        for name, opened, given in cases:
            with self.subTest(name), \
                    mock.patch.object(windows_api.ADVAPI32, "OpenProcessToken", return_value=opened), \
                    mock.patch.object(windows_api.USERENV, "GetUserProfileDirectoryW", return_value=given):
                with self.assertRaises(OSError):
                    windows_api.profile_directory()

    def test_no_environment_variable_moves_the_lock_folder(self):
        code = "import sys; sys.path.insert(0, sys.argv[1]); import lint_lock; print(lint_lock.lock_folder())"
        elsewhere = str(self.root)
        moved = dict(os.environ) | dict.fromkeys(("TEMP", "TMP", "USERPROFILE", "LOCALAPPDATA", "HOMEPATH"), elsewhere)
        for environment in (moved, {"SystemRoot": os.environ["SystemRoot"]}):
            done = subprocess.run([sys.executable, "-I", "-c", code, str(SCRIPTS)], env=environment, text=True,
                                  capture_output=True, check=True)
            self.assertEqual(Path(done.stdout.strip()), windows_api.profile_directory() / lint_lock.LOCK_FOLDER)
        self.assertEqual(lint_lock.LOCK_FOLDER, Path("AppData/Local/Temp/skeleton-solver-lint"))

    def test_the_lock_stands_in_its_folder_under_the_profile_directory(self):
        with (mock.patch.object(windows_api, "profile_directory", return_value=self.root),
              lint_lock.held(self.root)):
            self.assertTrue((self.root / "AppData/Local/Temp/skeleton-solver-lint" / lint_lock.LOCK_FILE).is_file())


if __name__ == "__main__":
    unittest.main()
