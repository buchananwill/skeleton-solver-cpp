"""Tests for how lint compiles a file. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import subprocess
import unittest
from unittest import mock

import lint_files
import lint_proof
import lint_tidy
import programs
from test_support import ScratchRepository
from programs import Refusal
from toolchains import TARGETS, Toolchain

TARGET = TARGETS[0]
OFF = '"exceptions_and_rtti": {"off": {"gnu_and_clang": [], "windows_definitions": []}}'
WRONG_TYPES = (
    ('{"warnings": {"gnu_and_clang": "-Wall", "clang": []}, ' + OFF + "}").encode(),
    ('{"warnings": {"gnu_and_clang": [1], "clang": []}, ' + OFF + "}").encode(),
    ('{"warnings": {"gnu_and_clang": [], "clang": {}}, ' + OFF + "}").encode(),
)


class BranchTest(unittest.TestCase):
    def test_joins_a_continued_line_and_numbers_where_it_starts(self):
        self.assertEqual([(first, joined) for first, _, joined in lint_tidy.logical_lines("a \\\nb\nc \\")],
                         [(1, "a b"), (3, "c ")])

    def test_names_the_branches_that_hold_code_of_their_own(self):
        source = "\n".join([
            "#if A", "#error no", "#elif B \\", "    || C", "int b();", "#else", "#if D", "#define E 1", "#endif",
            "#include <x>", "#endif", "int outside();", ""])
        marked, branches = lint_tidy.mark_branches(source)
        self.assertEqual([branch.line for branch in branches], [3, 7])
        self.assertEqual(marked.split("\n")[4:6], ["    || C", "#pragma lint_branch 1"])


class CompileFlagsTest(ScratchRepository):
    def flags(self, relative: str) -> list[str]:
        return lint_tidy.compile_flags(self.root, relative, TARGET, lint_tidy.read_flags(self.root))

    def test_takes_the_clang_set_whole_with_exceptions_and_rtti_off(self):
        flags = self.flags("solver/src/a.cpp")
        warnings = [flag for flag in flags if flag.startswith("-W")]
        # The warning spec's roster: nineteen shared by GCC and clang, and clang's eleven.
        self.assertEqual(len(set(warnings)), 30)
        self.assertLessEqual({"-Wall", "-Wswitch-enum", "-Wshadow-all", "-Wexit-time-destructors"}, set(warnings))
        self.assertLessEqual({"-fno-exceptions", "-fno-rtti", "-D_HAS_EXCEPTIONS=0"}, set(flags))

    def test_only_a_file_outside_solver_sees_the_tests_and_the_framework(self):
        self.assertNotIn("-isystem", self.flags("solver/src/a.cpp"))
        self.assertIn("-isystem", self.flags("tests/a.cpp"))

    def test_a_file_outside_solver_sees_what_the_demo_and_the_tools_publish(self):
        lint_proof.write(self.root, "demo/CMakeLists.txt", "target_include_directories(first PUBLIC one/include)\n"
                         "target_include_directories(second PRIVATE no)\n")
        lint_proof.write(self.root, "tools/reader/CMakeLists.txt", "target_include_directories(third PUBLIC include)\n")
        flags = self.flags("tests/a.cpp")
        self.assertIn(str(self.root / "demo" / "one" / "include"), flags)
        self.assertIn(str(self.root / "tools" / "reader" / "include"), flags)
        self.assertNotIn(str(self.root / "demo" / "no"), flags)
        self.assertNotIn(str(self.root / "demo" / "one" / "include"), self.flags("solver/src/a.cpp"))

    def test_a_header_is_read_as_one_and_the_end_guard_after_the_guard(self):
        flags = self.flags(lint_files.GUARD_END)
        self.assertEqual(flags[-4:], ["-x", "c++-header", "-include", str(self.root / lint_files.GUARD)])

    def test_the_flags_come_from_the_tree_that_is_judged(self):
        path = self.root / lint_files.DEVELOPMENT_FLAGS
        path.write_bytes(path.read_bytes().replace(b'"-Wcomma"', b'"-Wextra-tokens"'))
        self.assertIn("-Wextra-tokens", self.flags("solver/src/a.cpp"))
        for broken in (b"{", b"{}", b'{"warnings": [], "exceptions_and_rtti": {}}', None, *WRONG_TYPES):
            if broken is None:
                path.unlink()
            else:
                path.write_bytes(broken)
            with self.subTest(broken=broken), self.assertRaisesRegex(Refusal, "development_flags.json"):
                self.flags("solver/src/a.cpp")


class ExitCodeTest(ScratchRepository):
    def analysed(self, code: int, output: bytes) -> list[str]:
        done = subprocess.CompletedProcess([], code, output, b"")
        toolchain = mock.Mock(spec=Toolchain, clang_tidy="clang-tidy", environment={})
        with mock.patch.object(programs, "run", return_value=done):
            return [finding.check for finding in lint_tidy.tidy_findings(toolchain, self.root, "solver/src/a.cpp")]

    def test_a_run_that_ends_otherwise_than_with_success_or_diagnostics_did_not_finish(self):
        diagnostic = b"a.cpp:1:1: error: refused [google-runtime-int,-warnings-as-errors]\n"
        for code, output in ((0, diagnostic), (1, diagnostic)):
            with self.subTest(code=code):
                self.assertEqual(self.analysed(code, output), ["google-runtime-int"])
        self.assertEqual(self.analysed(0, b""), [])
        for code, output in ((1, b""), (3, diagnostic), (-11, diagnostic), (0xC0000005, diagnostic)):
            with self.subTest(code=code), self.assertRaisesRegex(Refusal, "clang-tidy failed"):
                self.analysed(code, output)


if __name__ == "__main__":
    unittest.main()
