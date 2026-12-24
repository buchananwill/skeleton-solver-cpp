"""Tests for the one command, run as a caller runs it. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import contextlib
import io
import os
import subprocess
import sys
import unittest
from pathlib import Path
from unittest import mock

import builds
import dev
import host_toolchain
import hosts
import lint
import lint_targets
import programs
import provision
import test_support
from programs import Refusal
from toolchains import REPOSITORY
from verdicts import Verdict


def run_dev(*arguments: str, root: Path = REPOSITORY, variables: dict[str, str] | None = None) -> tuple[int, list[str]]:
    done = subprocess.run([sys.executable, "-B", str(root / "Scripts" / "dev.py"), *arguments], cwd=root,
                          env=dict(os.environ) | (variables or {}), capture_output=True, text=True, check=False)
    return done.returncode, done.stdout.splitlines()


class VerdictTest(unittest.TestCase):
    def test_what_is_refused_is_incomplete_and_named(self):
        cases = ((("gat",), "gat: INCOMPLETE", "no operation named gat"),
                 (("gate", "solver"), "gate: INCOMPLETE", "gate does not take solver"),
                 ((), "dev: INCOMPLETE", "no operation was given"),
                 (("lint", "--fix"), "lint: INCOMPLETE", "lint does not take --fix"),
                 (("check", "solver"), "check: INCOMPLETE", "check does not take solver"),
                 (("format", "Scripts/dev.py"), "format: INCOMPLETE", "no covered C++ file at: Scripts/dev.py"))
        for arguments, last, reason in cases:
            with self.subTest(arguments=arguments):
                code, lines = run_dev(*arguments)
                self.assertEqual((code, lines[-1]), (2, last))
                self.assertIn(f"refused: {reason}", lines)

    def test_without_an_operation_every_operation_is_listed(self):
        _, lines = run_dev()
        listed = [line.split()[2] for line in lines if line.startswith("    python Scripts/dev.py ")]
        self.assertEqual(listed, ["format", "lint", "check", "check-full", "configure", "build", "test", "verify",
                                  "gate", "provision", "bundle", "render", "oracle", "viewer", "agent-check", "validate-changes",
                                  "tooling"])
        formatter = [line for line in lines if line.startswith("    python Scripts/dev.py format [path ...] ")]
        self.assertTrue(formatter and formatter[0].endswith("  apply the formatter"))

    def test_check_reports_the_commit_the_tree_and_the_waivers(self):
        code, lines = run_dev("check")
        self.assertEqual(lines[-1], {0: "check: PASS", 1: "check: FAIL"}[code])
        self.assertTrue([line for line in lines if line.startswith("commit: ")])
        self.assertTrue([line for line in lines if line in ("tree: clean", "tree: not clean")])
        self.assertTrue([line for line in lines if line.startswith(("waivers: none", "waiver: "))])


class ArgumentsTest(unittest.TestCase):
    def test_an_operation_is_held_to_the_arguments_it_declares(self):
        probe = dev.Operation(dev.with_toolchain(lambda _toolchain, _targets: Verdict.PASS), "<preset> [filter]", "", fewest=1,
                              most=2)
        with mock.patch.dict(dev.OPERATIONS, {"probe": probe}), contextlib.redirect_stdout(io.StringIO()):
            with self.assertRaisesRegex(Refusal, r"probe needs <preset> \[filter\]"):
                dev.dispatch("probe", [])
            with self.assertRaisesRegex(Refusal, "probe does not take a b c"):
                dev.dispatch("probe", ["a", "b", "c"])
            with mock.patch.object(host_toolchain, "resolve", test_support.resolved_toolchain):
                self.assertEqual(dev.dispatch("probe", ["a", "b"]), Verdict.PASS)


class LintScopeTest(unittest.TestCase):
    def scope_of(self, operation) -> lint_targets.Scope:
        with mock.patch.object(dev, "lint_and_report", return_value=Verdict.PASS) as reported:
            self.assertEqual(operation(test_support.resolved_toolchain(), []), Verdict.PASS)
        return reported.call_args.kwargs["scope"]

    def test_check_has_the_arm_target_read_the_files_that_branch_and_check_full_has_it_read_every_file(self):
        self.assertEqual(self.scope_of(dev.check_operation), lint_targets.Scope.ARCHITECTURE_BRANCHES)
        self.assertEqual(self.scope_of(dev.check_full_operation), lint_targets.Scope.EVERY_FILE)

    def test_check_full_is_a_listed_operation_that_takes_no_argument(self):
        operation = dev.OPERATIONS["check-full"]
        self.assertEqual((operation.fewest, operation.most), (0, 0))

    def test_a_lint_run_prints_how_many_files_the_arm_target_read(self):
        with mock.patch.object(lint, "lint_paths", return_value=lint.Report([], [])), \
                contextlib.redirect_stdout(io.StringIO()) as output:
            dev.lint_and_report(test_support.resolved_toolchain(), [])
        self.assertIn("ARM64 target: read 0 of 0 files", output.getvalue().splitlines())


class PresetOperationsTest(unittest.TestCase):
    def dispatch(self, name: str, targets: list[str]) -> Verdict:
        with mock.patch.object(host_toolchain, "resolve", test_support.resolved_toolchain), \
                contextlib.redirect_stdout(io.StringIO()):
            return dev.dispatch(name, targets)

    def test_a_goal_is_given_its_preset_and_for_test_a_filter(self):
        with mock.patch.object(builds, "run_goal", return_value=Verdict.PASS) as run_goal:
            self.assertEqual(self.dispatch("test", ["windows_msvc", "skeleton.version"]), Verdict.PASS)
            self.assertEqual(self.dispatch("build", ["linux_gcc"]), Verdict.PASS)
        goals = [(call.args[0], call.args[1], call.args[3:]) for call in run_goal.call_args_list]
        self.assertEqual(goals, [(builds.test, ["windows_msvc"], ("skeleton.version",)),
                                 (builds.build, ["linux_gcc"], (None,))])

    def test_a_goal_without_its_preset_or_with_a_third_argument_is_refused(self):
        for name, targets in (("configure", []), ("build", ["a", "b"]), ("test", ["a", "b", "c"])):
            with self.subTest(name=name), self.assertRaises(Refusal):
                self.dispatch(name, targets)

    def held_tree(self) -> mock._patch:
        """The tree clean at one commit throughout, whatever the working tree these tests run in holds."""
        def answer(_root: Path, word: str, *_rest: str) -> str:
            return "abc\n" if word == "rev-parse" else ""

        return mock.patch.object(programs, "git", side_effect=answer)

    def test_verify_passes_only_on_a_tree_clean_at_both_ends_at_one_commit(self):
        cases = (("abc\n", "", "abc\n", "", Verdict.PASS), ("abc\n", " M a.cpp\n", "abc\n", "", Verdict.INCOMPLETE),
                 ("abc\n", "", "abc\n", " M a.cpp\n", Verdict.INCOMPLETE),
                 ("abc\n", "", "def\n", "", Verdict.INCOMPLETE), ("abc\n", " M a.cpp\n", "def\n", "", Verdict.INCOMPLETE))
        for first, opened, last, closed, expected in cases:
            with self.subTest(first=first, opened=opened, last=last, closed=closed), \
                    mock.patch.object(programs, "git", side_effect=[first, opened, last, closed]), \
                    mock.patch.object(dev, "check_operation", return_value=Verdict.PASS), \
                    mock.patch.object(builds, "compare_pictures", return_value=Verdict.PASS), \
                    mock.patch.object(builds, "run_goal", return_value=Verdict.PASS):
                self.assertEqual(self.dispatch("verify", []), expected)

    def test_a_failed_check_outranks_a_tree_that_is_not_clean(self):
        with mock.patch.object(programs, "git", side_effect=["abc\n", " M a.cpp\n", "abc\n", " M a.cpp\n"]), \
                mock.patch.object(dev, "check_operation", return_value=Verdict.FAIL), \
                mock.patch.object(builds, "compare_pictures", return_value=Verdict.PASS), \
                mock.patch.object(builds, "run_goal", return_value=Verdict.PASS):
            self.assertEqual(self.dispatch("verify", []), Verdict.FAIL)

    def test_verify_runs_the_closing_presets_or_all_after_check(self):
        for targets, presets in (([], hosts.ROSTER.closing), (["all"], hosts.ROSTER.presets)):
            with self.subTest(targets=targets), mock.patch.object(dev, "check_operation", return_value=Verdict.PASS), \
                    self.held_tree(), \
                    mock.patch.object(builds, "compare_pictures", return_value=Verdict.PASS) as compare, \
                    mock.patch.object(builds, "run_goal", return_value=Verdict.PASS) as run_goal:
                self.assertEqual(self.dispatch("verify", targets), Verdict.PASS)
                self.assertEqual(run_goal.call_args.args[:2], (builds.test, presets))
                compare.assert_called_once_with(presets)

    def test_verify_takes_no_other_target(self):
        with self.assertRaisesRegex(Refusal, "verify takes no argument or all, not windows_msvc"):
            self.dispatch("verify", ["windows_msvc"])

    def test_verify_goes_on_past_a_failed_check_and_reports_the_worst_verdict(self):
        cases = ((Verdict.FAIL, Verdict.PASS, Verdict.FAIL), (Verdict.PASS, Verdict.INCOMPLETE, Verdict.INCOMPLETE),
                 (Verdict.INCOMPLETE, Verdict.FAIL, Verdict.FAIL), (Verdict.PASS, Verdict.PASS, Verdict.PASS))
        for checked, presets, expected in cases:
            with self.subTest(checked=checked, presets=presets), self.held_tree(), \
                    mock.patch.object(dev, "check_operation", return_value=checked), \
                    mock.patch.object(builds, "compare_pictures", return_value=Verdict.PASS), \
                    mock.patch.object(builds, "run_goal", return_value=presets) as run_goal:
                self.assertEqual(self.dispatch("verify", []), expected)
                run_goal.assert_called_once()

    def test_verify_fails_on_pictures_that_differ(self):
        with self.held_tree(), mock.patch.object(dev, "check_operation", return_value=Verdict.PASS), \
                mock.patch.object(builds, "compare_pictures", return_value=Verdict.FAIL), \
                mock.patch.object(builds, "run_goal", return_value=Verdict.PASS):
            self.assertEqual(self.dispatch("verify", []), Verdict.FAIL)

    def test_viewer_check_is_the_viewer_checks_verdict(self):
        for verdict in (Verdict.PASS, Verdict.FAIL, Verdict.INCOMPLETE):
            with self.subTest(verdict=verdict), mock.patch.object(builds, "check_viewer", return_value=verdict) as check:
                self.assertEqual(self.dispatch("viewer", ["check"]), verdict)
                check.assert_called_once()

    def test_viewer_run_gives_the_run_no_file_or_the_named_case_s_and_is_the_runs_verdict(self):
        with mock.patch.object(builds, "run_viewer", return_value=Verdict.PASS) as run:
            self.assertEqual(self.dispatch("viewer", ["run"]), Verdict.PASS)
            self.assertEqual(self.dispatch("viewer", ["run", "single_triangle"]), Verdict.PASS)
        self.assertEqual([call.args[1] for call in run.call_args_list],
                         [None, REPOSITORY / "tests/oracle/cases/single/triangle.case"])

    def test_viewer_run_refuses_a_case_the_index_does_not_name_and_more_than_one_id(self):
        for targets, message in ((["run", "nothing"], "no case named nothing"), (["run", "a", "b"], "")):
            with self.subTest(targets=targets), mock.patch.object(builds, "run_viewer") as run, \
                    self.assertRaisesRegex(Refusal, message):
                self.dispatch("viewer", targets)
            run.assert_not_called()

    def test_viewer_takes_run_or_check_and_never_a_preset_operation_s_arguments(self):
        for targets in ([], ["check", "windows_viewer"], ["windows_viewer"]):
            with self.subTest(targets=targets), mock.patch.object(builds, "check_viewer") as check, \
                    mock.patch.object(builds, "run_viewer") as run, self.assertRaises(Refusal):
                self.dispatch("viewer", targets)
            check.assert_not_called()
            run.assert_not_called()

    def test_render_draws_on_the_reference_preset_and_refuses_an_unknown_case(self):
        with mock.patch.object(builds, "run_goal", return_value=Verdict.PASS) as run_goal:
            self.assertEqual(self.dispatch("render", []), Verdict.PASS)
        self.assertEqual(run_goal.call_args.args[1], [hosts.ROSTER.reference])
        with self.assertRaisesRegex(Refusal, "no case named nothing"):
            self.dispatch("render", ["nothing"])


class HostRefusalTest(unittest.TestCase):
    def test_what_this_host_refuses_is_refused_by_its_reason_with_no_toolchain_resolved(self):
        for name, reason in hosts.ROSTER.refused_operations.items():
            with self.subTest(name=name), \
                    mock.patch.object(host_toolchain, "resolve", side_effect=AssertionError("resolved")), \
                    self.assertRaisesRegex(Refusal, reason):
                dev.dispatch(name, [])

    def test_what_this_host_refuses_ends_by_name_as_incomplete(self):
        for name, reason in hosts.ROSTER.refused_operations.items():
            code, lines = run_dev(name)
            self.assertEqual((code, lines[-1]), (2, f"{name}: INCOMPLETE"))
            self.assertTrue([line for line in lines if "refused:" in line and reason in line])

    @test_support.posix_only("provision is this host's")
    def test_provision_takes_no_argument_and_resolves_no_toolchain_first(self):
        with self.assertRaisesRegex(Refusal, "provision does not take a"):
            dev.dispatch("provision", ["a"])
        with mock.patch.object(host_toolchain, "resolve", side_effect=AssertionError("resolved")), \
                mock.patch.object(provision, "run") as run:
            self.assertEqual(dev.dispatch("provision", []), Verdict.PASS)
        run.assert_called_once_with()


@test_support.posix_only("Node's path on this host, whose runtime the exporter refuses by name (SSC.D528)")
class OracleHereTest(test_support.ScratchDirectory):
    def test_it_runs_the_exporter_by_this_host_s_node_and_gives_git_by_its_path(self):
        with mock.patch.object(programs, "require_tool", side_effect=lambda tool, _roots: tool) as require, \
                mock.patch.object(programs, "stream", return_value=0) as stream:
            self.assertEqual(dev.oracle_operation(mock.sentinel.toolchain, ["check"]), Verdict.PASS)
        self.assertEqual(require.call_args.args, (Path("/usr/local/bin/node"), [Path("/usr/local")]))
        command, environment, _cwd, _seconds = stream.call_args.args
        self.assertEqual(command[0], Path("/usr/local/bin/node"))
        self.assertTrue(environment["PATH"].endswith(":/usr/bin"))


@test_support.windows_only("the exporter runs on Windows, by Node at its fixed path there")
class OracleOperationTest(test_support.ScratchDirectory):
    def setUp(self):
        super().setUp()
        test_support.accept_every_tool(self)
        self.upstream = self.root / "upstream"
        self.upstream.mkdir()

    def perform(self, targets: list[str], code: int = 0) -> tuple[Verdict, list]:
        with mock.patch.object(programs, "stream", return_value=code) as stream:
            verdict = dev.oracle_operation(test_support.resolved_toolchain(), targets)
        return verdict, stream.call_args.args if stream.call_args else []

    def test_it_runs_the_exporter_by_node_at_its_fixed_path_with_git_reachable_and_a_limit(self):
        verdict, (command, environment, cwd, seconds) = self.perform(["check", str(self.upstream)])
        self.assertEqual(verdict, Verdict.PASS)
        self.assertEqual([str(part) for part in command],
                         [str(hosts.host_api.NODE), str(REPOSITORY / "tools" / "oracle" / "main.mjs"), "check",
                          str(self.upstream.resolve())])
        self.assertEqual((environment["PATH"], cwd, seconds),
                         (f"{hosts.host_api.SYSTEM32};{hosts.host_api.GIT.parent}", REPOSITORY, dev.ORACLE_SECONDS))

    def test_a_relative_root_is_read_from_the_repository(self):
        _, (command, *_rest) = self.perform(["check", "Scripts"])
        self.assertEqual(str(command[-1]), str((REPOSITORY / "Scripts").resolve()))

    def test_a_root_that_is_no_directory_is_refused_before_node_runs(self):
        with self.assertRaisesRegex(Refusal, "no upstream directory at nowhere"):
            self.perform(["export", "nowhere"])

    def test_the_exit_code_is_the_verdict(self):
        for code, expected in ((0, Verdict.PASS), (1, Verdict.FAIL), (2, Verdict.INCOMPLETE), (3, Verdict.FAIL)):
            with self.subTest(code=code):
                self.assertEqual(self.perform(["export"], code)[0], expected)

    def test_a_run_past_its_limit_fails(self):
        with mock.patch.object(programs, "stream", side_effect=programs.Timeout("ran past it")), \
                contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(dev.oracle_operation(test_support.resolved_toolchain(), ["export"]), Verdict.FAIL)

    def test_another_mode_is_refused(self):
        with self.assertRaisesRegex(Refusal, "oracle does not take emit: export or check"):
            self.perform(["emit"], 0)


class WritingAndFailingTest(test_support.ScratchDirectory):
    def setUp(self):
        super().setUp()
        test_support.copy_tools(self.root)
        self.source = self.root / "solver" / "src" / "a.cpp"
        self.source.parent.mkdir(parents=True, exist_ok=True)

    def test_format_rewrites_the_named_file(self):
        self.source.write_bytes(b"int  f();\n")
        code, lines = run_dev("format", "solver/src/a.cpp", root=self.root)
        self.assertEqual((code, lines[-2:]), (0, ["formatted solver/src/a.cpp", "format: PASS"]))
        self.assertEqual(self.source.read_bytes(), b"int f();\n")

    def test_a_finding_fails_lint_and_changes_no_file(self):
        self.source.write_bytes(b"long  f();\n")
        code, lines = run_dev("lint", root=self.root)
        self.assertEqual((code, lines[-1], lines[-2]), (1, "lint: FAIL", "findings: 2"))
        self.assertTrue([line for line in lines if line.startswith("solver/src/a.cpp:1: google-runtime-int: ")])
        self.assertTrue([line for line in lines if line.startswith("solver/src/a.cpp:1: format: ")])
        self.assertEqual(self.source.read_bytes(), b"long  f();\n")

    def test_a_character_the_console_lacks_costs_neither_findings_nor_verdict(self):
        self.source.write_bytes('static_assert(sizeof(int) == 1, "\u0394");\n'.encode())
        code, lines = run_dev("lint", root=self.root, variables={"PYTHONIOENCODING": "cp1252"})
        self.assertEqual((code, lines[-1]), (1, "lint: FAIL"))
        self.assertTrue([line for line in lines if "clang-diagnostic-error" in line and r"\u0394" in line])

    def test_a_tool_that_cannot_be_loaded_still_ends_with_its_verdict(self):
        (self.root / "Scripts" / "lint_waivers.py").write_bytes(b"WAIVERS = (\n")
        code, lines = run_dev("lint", root=self.root)
        self.assertEqual((code, lines[-1]), (2, "lint: INCOMPLETE"))
        self.assertTrue([line for line in lines if line.startswith("SyntaxError")])

    def test_whatever_stops_an_operation_it_ends_with_its_verdict(self):
        (self.root / "Scripts" / "lint_waivers.py").write_bytes(b"Waiver = None\nWAIVERS = (None,)\n")
        code, lines = run_dev("lint", root=self.root)
        self.assertEqual((code, lines[-1]), (2, "lint: INCOMPLETE"))
        self.assertIn("refused: the operation could not run to its end", lines)


class CheckOperationTest(test_support.ScratchDirectory):
    """`check` over a scratch tree that holds the real library and the files the source checks read."""

    def setUp(self):
        super().setUp()
        test_support.copy_tools(self.root)
        test_support.seed_source_inputs(self.root)
        self.elsewhere = self.root / "demo" / "a.cpp"  # outside solver/, which the source checks hold to their rules
        self.elsewhere.parent.mkdir()
        self.notices = self.root / "solver" / "THIRD_PARTY_NOTICES.md"

    def check(self) -> tuple[int, list[str]]:
        test_support.commit_all(self.root)
        return run_dev("check", root=self.root)

    def test_check_passes_a_clean_tree_and_fails_one_with_a_lint_finding(self):
        for text, expected in ((b"int f();\n", (0, "check: PASS")), (b"long f();\n", (1, "check: FAIL"))):
            with self.subTest(text=text):
                self.elsewhere.write_bytes(text)
                code, lines = self.check()
                self.assertEqual((code, lines[-1]), expected)
                self.assertIn("tree: clean", lines)
                self.assertIn("clang-tidy left to viewer check: 0 files", lines)

    def test_check_fails_on_a_source_finding_that_lint_does_not_see(self):
        self.elsewhere.write_bytes(b"int f();\n")
        self.notices.write_bytes(self.notices.read_bytes() + b"\nGoogleTest\n")
        code, lines = self.check()
        self.assertEqual((code, lines[-2:]), (1, ["findings: 1", "check: FAIL"]))
        self.assertTrue([line for line in lines
                         if line.startswith("solver/THIRD_PARTY_NOTICES.md:") and "source-forbidden-name" in line])

    def test_check_leaves_the_window_s_clang_tidy_to_viewer_check_and_prints_how_many_files_that_is(self):
        window = self.root / "demo" / "viewer" / "a.cpp"
        window.parent.mkdir()
        window.write_bytes(b"long f();\n")  # clang-tidy's google-runtime-int, which `check` fails anywhere else
        self.elsewhere.write_bytes(b"int g();\n")
        code, lines = self.check()
        self.assertEqual((code, lines[-1]), (0, "check: PASS"))
        self.assertIn("clang-tidy left to viewer check: 1 files", lines)

    def test_check_says_that_the_tree_is_not_clean(self):
        self.elsewhere.write_bytes(b"int f();\n")
        test_support.commit_all(self.root)
        (self.root / "notes.txt").write_bytes(b"unsaved\n")
        code, lines = run_dev("check", root=self.root)
        self.assertEqual((code, lines[-1]), (0, "check: PASS"))
        self.assertIn("tree: not clean", lines)


if __name__ == "__main__":
    unittest.main()
