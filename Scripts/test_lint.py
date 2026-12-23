"""Tests for the format and lint operations. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import contextlib
import io
import subprocess
import unittest
from unittest import mock

import lint
import lint_files
import lint_tidy
import programs
from lint_files import Finding
from lint_waivers import Waiver, waivers_on_host
from test_support import resolved_toolchain, ScratchRepository, standard_targets
from programs import Refusal
from toolchains import Verdict


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = resolved_toolchain()


class FormatTest(ScratchRepository):
    def test_format_writes_lf_and_reports_only_what_changed(self):
        crlf = self.write("solver/src/a.cpp", "int  f();\r\n")
        clean = self.write("solver/src/b.cpp", "int f();\n")
        self.assertEqual([finding.message for finding in lint.format_findings(TOOLCHAIN, self.root,
                                                                              "solver/src/a.cpp")],
                         ["CRLF line endings; run dev.py format"])
        self.assertEqual(lint.format_files(TOOLCHAIN, self.root, []), ["solver/src/a.cpp"])
        self.assertEqual(crlf.read_bytes(), b"int f();\n")
        self.assertEqual(clean.read_bytes(), b"int f();\n")

    def test_an_ignore_file_above_the_tree_does_not_silence_the_formatter(self):
        self.write("inner/a.cpp", "int  f();\n")
        self.write(".clang-format-ignore", "*\ninner/*\n**/*.cpp\n")
        self.assertEqual(len(lint.format_findings(TOOLCHAIN, self.root, "inner/a.cpp")), 1)

    def test_standard_input_is_named_beneath_the_file_so_that_the_name_is_no_file_and_keeps_its_suffix(self):
        self.write("solver/src/a.cpp", "int f();\n")
        self.write("solver/include/skeleton_solver/b.h", "int g();\n")
        for relative in ("solver/src/a.cpp", "solver/include/skeleton_solver/b.h"):
            with self.subTest(relative=relative):
                assumed = lint.assumed_name(self.root, relative)
                self.assertEqual(assumed, self.root / relative / relative.rsplit("/", 1)[1])
                self.assertTrue((self.root / relative).is_file())
                self.assertFalse(assumed.exists())

    def test_an_empty_output_for_a_file_with_content_is_refused_and_never_written(self):
        path = self.write("solver/src/a.cpp", "int  f();\n")
        empty = subprocess.CompletedProcess([], 0, b"", b"")
        real = programs.run_or_refuse

        def formatter_gives_nothing(what, *arguments, **keywords):
            # Listing the files is git's call through the same function, and it stays real.
            return empty if what.startswith("clang-format") else real(what, *arguments, **keywords)

        with mock.patch.object(programs, "run_or_refuse", side_effect=formatter_gives_nothing):
            with self.assertRaisesRegex(Refusal, "no output for solver/src/a.cpp"):
                lint.format_files(TOOLCHAIN, self.root, [])
        self.assertEqual(path.read_bytes(), b"int  f();\n")

    def test_an_empty_file_that_the_formatter_leaves_empty_is_no_refusal(self):
        self.write("solver/src/a.cpp", "")
        self.assertEqual(lint.read_and_format(TOOLCHAIN, self.root, "solver/src/a.cpp"), (b"", b""))

    def test_another_extension_is_refused_before_anything_is_written(self):
        first = self.write("solver/src/a.cpp", "int  f();\n")
        self.write("solver/src/b.hpp", "int  f();\n")
        with self.assertRaisesRegex(Refusal, "b.hpp"):
            lint.format_files(TOOLCHAIN, self.root, [])
        self.assertEqual(first.read_bytes(), b"int  f();\n")


class WaiverTest(ScratchRepository):
    PATH = "solver/src/a.cpp"
    TEXT = "long host_width();\nlong host_width_again();\n"

    def left(self, waivers: list[Waiver], text: str = TEXT, check: str = "google-runtime-int") -> list[tuple[int, str]]:
        """What stands of a finding on each of the file's two lines, once the waivers are applied."""
        self.write(self.PATH, text)
        found = [Finding(self.PATH, line, check, "refused") for line in (1, 2)]
        return [(finding.line, finding.check) for finding in lint.apply_waivers(self.root, found, waivers)]

    def waiver(self, line: str, check: str = "google-runtime-int") -> Waiver:
        return Waiver(self.PATH, check, line, "the host's type")

    def test_a_waiver_drops_the_one_line_it_names(self):
        for check in ("google-runtime-int", "skeleton-raw-pointer"):
            with self.subTest(check=check):
                both = [self.waiver("long host_width();", check), self.waiver("long host_width_again();", check)]
                self.assertEqual(self.left(both, check=check), [])
                self.assertEqual(self.left(both[1:], check=check), [(1, check)])

    def test_a_stale_waiver_fails(self):
        self.assertEqual(self.left([self.waiver("long gone();")]),
                         [(1, "google-runtime-int"), (2, "google-runtime-int"), (0, "waiver")])

    def test_an_ambiguous_waiver_fails_and_drops_nothing(self):
        self.assertEqual(self.left([self.waiver("long f();")], text="long f();\nlong f();\n"),
                         [(1, "google-runtime-int"), (2, "google-runtime-int"), (0, "waiver")])

    def test_a_waiver_of_the_waivers_reports_removes_none_of_them(self):
        stale = self.waiver("long gone();")
        left = self.left([stale, self.waiver("", "waiver")])
        self.assertEqual(left, [(1, "google-runtime-int"), (2, "google-runtime-int"), (0, "waiver"), (0, "waiver")])

    def test_compiler_diagnostics_formatting_suppressions_pointer_members_and_waivers_cannot_be_waived(self):
        for check in ("clang-diagnostic-error", "clang-diagnostic-shadow", "format", "skeleton-suppression",
                      "skeleton-raw-pointer-member", "waiver"):
            with self.subTest(check=check):
                left = self.left([self.waiver("long host_width();", check)], check=check)
                self.assertEqual(left, [(1, check), (2, check), (0, "waiver")])


class WholeTreeTest(ScratchRepository):
    def test_lint_passes_a_tree_with_no_cpp(self):
        self.assertEqual(lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets()), lint.Report([], []))

    def test_the_violating_files_are_formatted_but_not_linted(self):
        for name in lint_files.NOT_LINTED:
            self.write(name, "int*  counter = 0;\n")
        report = lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets())
        self.assertEqual({(finding.path, finding.check) for finding in report.findings},
                         {(name, "format") for name in lint_files.NOT_LINTED})

    def test_a_file_that_is_not_linted_still_holds_no_suppression(self):
        for name in lint_files.NOT_LINTED:
            self.write(name, "int counter = 0; // NOLINT\n")
        report = lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets())
        self.assertEqual({(finding.path, finding.check) for finding in report.findings},
                         {(name, "skeleton-suppression") for name in lint_files.NOT_LINTED})

    def test_a_partial_run_judges_only_the_waivers_of_its_files(self):
        self.write("solver/src/a.cpp", "long f();\n")
        self.write("solver/src/b.cpp", "int g();\n")
        waivers = [Waiver("solver/src/a.cpp", "google-runtime-int", "long f();", "the host's type")]
        for paths in ([], [str(self.root / "solver/src/b.cpp")]):
            with self.subTest(paths=paths):
                report = lint.lint_paths(TOOLCHAIN, self.root, paths, waivers, targets=standard_targets())
                self.assertEqual([finding.check for finding in report.findings if finding.check in
                                  ("waiver", "google-runtime-int")], [])

    def test_a_window_file_is_formatted_and_read_as_text_and_its_compiled_analysis_is_left_to_viewer_check(self):
        self.write("demo/viewer/a.cpp", "enum  a {};\n")
        with mock.patch.object(lint_tidy, "tidy_findings") as tidy, \
                mock.patch.object(lint_tidy, "unreached_findings") as unreached:
            report = lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets())
        tidy.assert_not_called()
        unreached.assert_not_called()
        self.assertEqual({(finding.path, finding.check) for finding in report.findings},
                         {("demo/viewer/a.cpp", "format"), ("demo/viewer/a.cpp", "skeleton-enum-class")})

    def test_a_waiver_of_what_only_viewer_check_says_is_neither_applied_nor_stale_in_lint(self):
        self.write("demo/viewer/a.cpp", "int f();\n")
        waivers = [Waiver("demo/viewer/a.cpp", "misc-include-cleaner", "#include <vector>", "the host's header"),
                   Waiver("demo/viewer/a.cpp", lint_tidy.UNREACHED_BRANCH_CHECK, "#if A", "a branch")]
        report = lint.lint_paths(TOOLCHAIN, self.root, [], waivers, targets=standard_targets())
        self.assertEqual(report, lint.Report([], []))

    def test_only_a_waiver_of_a_window_files_compiled_analysis_is_viewer_checks(self):
        rows = (("demo/viewer/a.cpp", "misc-include-cleaner", True),
                ("demo/viewer/a.cpp", "google-runtime-int", True),
                ("demo/viewer/a.cpp", lint_tidy.UNREACHED_BRANCH_CHECK, True),
                ("demo/viewer/a.cpp", "skeleton-raw-pointer", False),
                ("demo/drawing/a.cpp", "misc-include-cleaner", False))
        for path, check, left in rows:
            with self.subTest(path=path, check=check):
                self.assertEqual(lint.is_left_to_viewer_check(Waiver(path, check, "int f();", "why")), left)

    def test_window_files_are_the_covered_files_beneath_the_two_directories(self):
        for name in ("demo/viewer/b.h", "demo/viewer/a.cpp", "demo/viewer/notes.txt", "tests/viewer_check/main.cpp",
                     "demo/drawing/a.cpp", "tests/a.cpp"):
            self.write(name, "")
        self.assertEqual(lint.window_files(self.root), ["demo/viewer/a.cpp", "demo/viewer/b.h",
                                                        "tests/viewer_check/main.cpp"])

    def test_the_window_report_runs_the_compiled_analysis_of_each_window_file_and_applies_its_waivers(self):
        self.write("demo/viewer/a.cpp", "#include <vector>\nint f();\n")
        self.write("demo/viewer/b.cpp", "int g();\n")
        self.write("demo/drawing/c.cpp", "int h();\n")
        waived = Finding("demo/viewer/a.cpp", 1, "misc-include-cleaner", "unused")
        kept = Finding("demo/viewer/b.cpp", 1, "misc-include-cleaner", "unused")
        analysed: list[str] = []

        def tidy(job):
            analysed.append(job.relative)
            return [waived] if job.relative.endswith("a.cpp") else [kept]

        waiver = Waiver("demo/viewer/a.cpp", "misc-include-cleaner", "#include <vector>", "the host's header")
        with mock.patch.object(lint_tidy, "tidy_findings", tidy), \
                mock.patch.object(lint_tidy, "unreached_findings", return_value=[]):
            report = lint.window_report(TOOLCHAIN, self.root, [waiver])
        self.assertEqual(report, lint.Report([kept], []))
        self.assertEqual(sorted(analysed), ["demo/viewer/a.cpp", "demo/viewer/b.cpp"])

    def test_a_window_pass_that_cannot_run_is_a_refusal_and_loses_no_other_finding(self):
        self.write("demo/viewer/a.cpp", "int f();\n")
        found = Finding("demo/viewer/a.cpp", 1, lint_tidy.UNREACHED_BRANCH_CHECK, "never compiled")
        with mock.patch.object(lint_tidy, "tidy_findings", side_effect=Refusal("clang-tidy failed on a.cpp")), \
                mock.patch.object(lint_tidy, "unreached_findings", return_value=[found]):
            report = lint.window_report(TOOLCHAIN, self.root, [])
        self.assertEqual(report, lint.Report([found], ["clang-tidy failed on a.cpp"]))

    def test_a_window_finding_in_another_file_names_each_file_whose_analysis_said_it(self):
        self.write("demo/viewer/a.cpp", "int f();\n")
        self.write("demo/viewer/b.cpp", "int g();\n")
        header = Finding("C:/sdk/include/exception", 108, "clang-analyzer-cplusplus.InnerPointer", "used after")
        with mock.patch.object(lint_tidy, "tidy_findings", return_value=[header]), \
                mock.patch.object(lint_tidy, "unreached_findings", return_value=[]):
            report = lint.window_report(TOOLCHAIN, self.root, [])
        self.assertEqual(report.findings, [header._replace(message="used after (analysing demo/viewer/a.cpp)"),
                                           header._replace(message="used after (analysing demo/viewer/b.cpp)")])

    def test_a_waiver_is_not_called_stale_where_its_pass_could_not_run(self):
        self.write("solver/src/a.cpp", "long f();\n")
        waivers = [Waiver("solver/src/a.cpp", "google-runtime-int", "long f();", "the host's type")]
        with mock.patch.object(lint_tidy, "tidy_findings", side_effect=Refusal("clang-tidy failed on a.cpp")):
            report = lint.lint_paths(TOOLCHAIN, self.root, [], waivers, targets=standard_targets())
        self.assertEqual(report, lint.Report([], ["clang-tidy failed on a.cpp"]))

    def test_a_byte_order_mark_hides_nothing_on_the_first_line(self):
        self.write("solver/src/a.cpp", "\ufeff#include <chrono>\n")
        self.write("solver/src/b.h", "\ufeff#pragma once\n")
        report = lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets())
        checks = {(finding.path, finding.check) for finding in report.findings}
        self.assertIn(("solver/src/a.cpp", "skeleton-ambient-header"), checks)
        self.assertNotIn(("solver/src/b.h", "skeleton-pragma-once"), checks)

    def test_a_pass_that_cannot_run_loses_no_other_finding(self):
        self.write("solver/src/a.cpp", "float  a;\n")
        self.write("solver/src/b.cpp", "float b;\n")

        def refuse_a(job):
            if job.relative.endswith("a.cpp"):
                raise Refusal("clang-tidy failed on a.cpp")
            return []

        with mock.patch.object(lint_tidy, "tidy_findings", refuse_a):
            report = lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=standard_targets())
        self.assertEqual(report.refusals, ["clang-tidy failed on a.cpp"])
        self.assertEqual([(finding.path, finding.check) for finding in report.findings],
                         [("solver/src/a.cpp", "format"), ("solver/src/a.cpp", "skeleton-float-type"),
                          ("solver/src/b.cpp", "skeleton-float-type")])


class VerdictTest(unittest.TestCase):
    def test_a_finding_outranks_what_could_not_run(self):
        finding = Finding("solver/src/a.cpp", 1, "format", "not formatted")
        cases = ((lint.Report([], []), Verdict.PASS), (lint.Report([finding], []), Verdict.FAIL),
                 (lint.Report([], ["clang-tidy failed"]), Verdict.INCOMPLETE),
                 (lint.Report([finding], ["clang-tidy failed"]), Verdict.FAIL))
        for report, verdict in cases:
            with self.subTest(report=report), contextlib.redirect_stdout(io.StringIO()) as printed:
                self.assertEqual(lint.report_findings(report), verdict)
            self.assertEqual(printed.getvalue().count("refused: "), len(report.refusals))


class HostScopedWaiverTest(ScratchRepository):
    PATH = "solver/src/a.cpp"
    LINE = "int f();"
    CHECK = "bugprone-unchecked-optional-access"

    def setUp(self):
        super().setUp()
        self.write(self.PATH, f"{self.LINE}\n")
        self.scoped = Waiver(self.PATH, self.CHECK, self.LINE, "a guard the check does not follow", linux_only=True)
        self.everywhere = Waiver(self.PATH, "clang-diagnostic-unused", self.LINE, "why")

    def applied(self, findings: list[Finding], waivers: tuple[Waiver, ...]) -> list[Finding]:
        return lint.apply_waivers(self.root, findings, waivers)

    def test_this_linux_host_applies_a_linux_only_waiver(self):
        waivers = waivers_on_host([self.scoped, self.everywhere], applies_linux_only=True)
        self.assertEqual(waivers, (self.scoped, self.everywhere))
        finding = Finding(self.PATH, 1, self.CHECK, "unchecked access")
        self.assertEqual(self.applied([finding], (self.scoped,)), [])

    def test_windows_ignores_a_linux_only_waiver_so_it_never_calls_it_stale(self):
        waivers = waivers_on_host([self.scoped, self.everywhere], applies_linux_only=False)
        self.assertEqual(waivers, (self.everywhere,))
        self.assertEqual(self.applied([], waivers_on_host([self.scoped], applies_linux_only=False)), [])

    def test_a_linux_only_waiver_that_matches_nothing_on_linux_is_stale(self):
        (stale,) = self.applied([], waivers_on_host([self.scoped], applies_linux_only=True))
        self.assertEqual((stale.check, stale.path), (lint.WAIVER_CHECK, self.PATH))
        self.assertIn("stale", stale.message)


if __name__ == "__main__":
    unittest.main()
