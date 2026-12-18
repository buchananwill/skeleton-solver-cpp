"""Tests for lint and formatting: python -m unittest test_lint (from this directory)."""

from __future__ import annotations

import shutil
import tempfile
import unittest
from pathlib import Path

import lint
import toolchains
from lint_waivers import Waiver
from toolchains import REPOSITORY, Refusal

LONG = "long host_width();\nlong host_width_again();\n"


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = toolchains.resolve()


class ScratchRepository(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        for name in (lint.FORMAT_CONFIG, lint.TIDY_CONFIG):
            shutil.copy(REPOSITORY / name, self.root / name)
        toolchains.git(self.root, "init", "-q")

    def tearDown(self):
        self.tmp.cleanup()

    def write(self, name: str, text: str) -> Path:
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode())
        return path


class CoveredFilesTest(ScratchRepository):
    def test_covers_unignored_cpp_but_the_vendored_framework_and_ue_src(self):
        for name in ("solver/src/a.cpp", "solver/src/b.hpp", "solver/src/notes.txt", "build/c.cpp",
                     "tests/third_party/googletest/src/d.cc", "ue-src/e.cpp"):
            self.write(name, "")
        self.write(".gitignore", "/build/\n")
        self.assertEqual(lint.cpp_files(lint.listed_files(self.root)), ["solver/src/a.cpp", "solver/src/b.hpp"])
        self.assertTrue(lint.covers(self.root, self.root / "solver/src/a.cpp"))
        for other in ("build/c.cpp", "tests/third_party/googletest/src/d.cc", "solver/src/notes.txt",
                      "../outside.cpp"):
            with self.subTest(other=other):
                self.assertFalse(lint.covers(self.root, self.root / other))

    def test_a_tracked_file_that_was_deleted_is_not_listed(self):
        path = self.write("solver/src/a.cpp", "")
        toolchains.git(self.root, "add", "-A")
        path.unlink()
        self.assertNotIn("solver/src/a.cpp", lint.listed_files(self.root))

    def test_a_path_selects_a_file_or_the_files_beneath_a_directory(self):
        covered = ["solver/src/a.cpp", "solver/src/b.cpp", "tests/c.cpp"]
        self.assertEqual(lint.select(self.root, covered, []), covered)
        self.assertEqual(lint.select(self.root, covered, [str(self.root / "solver")]), covered[:2])
        self.assertEqual(lint.select(self.root, covered, [str(self.root / "tests/c.cpp")]), covered[2:])
        self.assertEqual(lint.select(self.root, covered, [str(self.root)]), covered)
        for missing in ("solver/src/z.cpp", "solv", "../outside"):
            with self.subTest(missing=missing), self.assertRaises(Refusal):
                lint.select(self.root, covered, [str(self.root / missing)])

    def test_another_configuration_or_extension_fails_the_tree(self):
        listed = [".clang-format", ".clang-tidy", "solver/.clang-tidy", "tests/.clang-format-ignore",
                  "_clang-format", "solver/src/a.inl", "solver/src/b.H", "solver/src/c.cpp"]
        found = {(finding.path, finding.check) for finding in lint.tree_findings(listed)}
        self.assertEqual(found, {("solver/.clang-tidy", "refused-configuration"),
                                 ("tests/.clang-format-ignore", "refused-configuration"),
                                 ("_clang-format", "refused-configuration"),
                                 ("solver/src/a.inl", "refused-extension"),
                                 ("solver/src/b.H", "refused-extension")})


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

    def test_another_extension_is_refused_before_anything_is_written(self):
        first = self.write("solver/src/a.cpp", "int  f();\n")
        self.write("solver/src/b.hpp", "int  f();\n")
        with self.assertRaisesRegex(Refusal, "b.hpp"):
            lint.format_files(TOOLCHAIN, self.root, [])
        self.assertEqual(first.read_bytes(), b"int  f();\n")


class TextRuleTest(unittest.TestCase):
    def test_blanks_comments_and_literals_but_keeps_include_paths_and_digit_separators(self):
        source = lint.scan('#include "a.h"\nint x = 1\'000; // new\n/* delete\n */ auto y = R"(float)" \'n\';\n')
        self.assertEqual(source.code,
                         '#include "a.h"\nint x = 1\'000;       \n         \n    auto y = R"       " \' \';\n')
        self.assertEqual(source.comments, [(3, "/* delete\n */")])

    def test_reports_the_line_of_the_offence(self):
        found = lint.text_findings("solver/src/a.cpp", "void offset(int width,\n            bool inward);\n")
        self.assertEqual([(finding.line, finding.check) for finding in found], [(2, "skeleton-bool-parameter")])

    def test_each_rule_keeps_to_its_part_of_the_tree(self):
        cases = (("float width;\n", "skeleton-float-type", "solver/src/a.cpp", "tests/a.cpp"),
                 ("TEST(a, b);\n", "skeleton-static-registration", "tests/a.cpp", "solver/src/a.cpp"),
                 ("int set_for_testing();\n", "skeleton-test-seam", "solver/src/a.cpp", "tests/a.cpp"),
                 ("#pragma pack()\n", "skeleton-suppression", "solver/src/a.cpp", lint.GUARD))
        for text, check, inside, outside in cases:
            with self.subTest(check=check):
                self.assertIn(check, [finding.check for finding in lint.text_findings(inside, text)])
                self.assertNotIn(check, [finding.check for finding in lint.text_findings(outside, text)])


class BranchTest(unittest.TestCase):
    def test_names_the_branches_that_hold_code_of_their_own(self):
        source = "\n".join([
            "#if A", "#error no", "#elif B \\", "    || C", "int b();", "#else", "#if D", "#define E 1", "#endif",
            "#include <x>", "#endif", "int outside();", ""])
        marked, branches = lint.mark_branches(source)
        self.assertEqual([branch.line for branch in branches], [3, 7])
        self.assertEqual(marked.split("\n")[4:6], ["    || C", "#pragma lint_branch 1"])


class WaiverTest(ScratchRepository):
    PATH = "solver/src/a.cpp"

    def apply(self, *lines_and_waivers: tuple[Waiver, ...]) -> list[str]:
        self.write(self.PATH, LONG + "long host_width();\n")
        found = [lint.Finding(self.PATH, line, "google-runtime-int", "long") for line in (1, 2)]
        return [f"{finding.line}:{finding.check}:{finding.message}"
                for finding in lint.apply_waivers(self.root, found, lines_and_waivers)]

    def waiver(self, line: str, check: str = "google-runtime-int") -> Waiver:
        return Waiver(self.PATH, check, line, "the host's type")

    def test_a_waiver_drops_the_one_line_it_names(self):
        self.assertEqual(self.apply(self.waiver("long host_width();"), self.waiver("long host_width_again();")), [])
        self.assertEqual(self.apply(self.waiver("long host_width_again();")), ["1:google-runtime-int:long"])

    def test_a_stale_waiver_fails(self):
        self.assertIn("0:waiver:stale: google-runtime-int matches 0 lines reading: long gone();",
                      self.apply(self.waiver("long gone();")))

    def test_an_ambiguous_waiver_fails_and_drops_nothing(self):
        self.write(self.PATH, "long f();\nlong f();\n")
        found = [lint.Finding(self.PATH, line, "google-runtime-int", "long") for line in (1, 2)]
        left = lint.apply_waivers(self.root, found, [self.waiver("long f();")])
        self.assertEqual([(finding.line, finding.check) for finding in left],
                         [(1, "google-runtime-int"), (2, "google-runtime-int"), (0, "waiver")])

    def test_compiler_diagnostics_formatting_and_suppressions_cannot_be_waived(self):
        self.write(self.PATH, "int x;\n")
        for check in ("clang-diagnostic-error", "clang-diagnostic-shadow", "format", "skeleton-suppression"):
            with self.subTest(check=check):
                found = [lint.Finding(self.PATH, 1, check, "refused")]
                left = lint.apply_waivers(self.root, found, [self.waiver("int x;", check)])
                self.assertEqual([finding.check for finding in left], [check, "waiver"])


class WholeTreeTest(ScratchRepository):
    def test_lint_passes_a_tree_with_no_cpp(self):
        self.assertEqual(lint.lint(TOOLCHAIN, self.root, [], []), [])

    def test_the_six_violating_files_are_formatted_but_not_linted(self):
        for name in lint.NOT_LINTED:
            self.write(name, "int*  counter = 0;\n")
        found = lint.lint(TOOLCHAIN, self.root, [], [])
        self.assertEqual({(finding.path, finding.check) for finding in found},
                         {(name, "format") for name in lint.NOT_LINTED})

    def test_a_partial_run_judges_only_the_waivers_of_its_files(self):
        self.write("solver/src/a.cpp", "long f();\n")
        self.write("solver/src/b.cpp", "int g();\n")
        waivers = [Waiver("solver/src/a.cpp", "google-runtime-int", "long f();", "the host's type")]
        for paths in ([], [str(self.root / "solver/src/b.cpp")]):
            with self.subTest(paths=paths):
                found = lint.lint(TOOLCHAIN, self.root, paths, waivers)
                self.assertEqual([finding.check for finding in found if finding.check in
                                  ("waiver", "google-runtime-int")], [])


if __name__ == "__main__":
    unittest.main()
