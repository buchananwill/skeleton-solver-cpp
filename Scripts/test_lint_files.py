"""Tests for which files lint takes and how it reads them. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

import lint_files
import programs
from test_support import ScratchRepository
from programs import Refusal
from toolchains import REPOSITORY


class CoveredFilesTest(ScratchRepository):
    def test_covers_unignored_cpp_but_the_vendored_framework_and_ue_src(self):
        for name in ("solver/src/a.cpp", "solver/src/b.hpp", "solver/src/notes.txt", "build/c.cpp",
                     "tests/third_party/googletest/src/d.cc", "ue-src/e.cpp"):
            self.write(name, "")
        self.write(".gitignore", "/build/\n")
        self.assertEqual(lint_files.cpp_files(lint_files.listed_files(self.root)),
                         ["solver/src/a.cpp", "solver/src/b.hpp"])
        self.assertTrue(lint_files.covers(self.root, self.root / "solver/src/a.cpp"))
        for other in ("build/c.cpp", "tests/third_party/googletest/src/d.cc", "solver/src/notes.txt",
                      "../outside.cpp"):
            with self.subTest(other=other):
                self.assertFalse(lint_files.covers(self.root, self.root / other))

    def test_a_tracked_file_that_was_deleted_is_not_listed(self):
        path = self.write("solver/src/a.cpp", "")
        programs.git(self.root, "add", "-A")
        path.unlink()
        self.assertNotIn("solver/src/a.cpp", lint_files.listed_files(self.root))

    def test_a_path_selects_a_file_or_the_files_beneath_a_directory(self):
        covered = ["solver/src/a.cpp", "solver/src/b.cpp", "tests/c.cpp"]
        self.assertEqual(lint_files.select(self.root, covered, []), covered)
        self.assertEqual(lint_files.select(self.root, covered, [str(self.root / "solver")]), covered[:2])
        self.assertEqual(lint_files.select(self.root, covered, [str(self.root / "tests/c.cpp")]), covered[2:])
        self.assertEqual(lint_files.select(self.root, covered, [str(self.root)]), covered)
        for missing in ("solver/src/z.cpp", "solv", "../outside"):
            with self.subTest(missing=missing), self.assertRaisesRegex(Refusal, "no covered C"):
                lint_files.select(self.root, covered, [str(self.root / missing)])

    def test_the_window_is_the_two_directories_and_nothing_beside_them(self):
        for name in ("demo/viewer/main.cpp", "demo/viewer/panels/a.h", "tests/viewer_check/main.cpp"):
            with self.subTest(name=name):
                self.assertTrue(lint_files.in_window(name))
        for name in ("demo/viewer_state/a.cpp", "demo/drawing/src/a.cpp", "tests/viewer_check_extra/a.cpp",
                     "solver/src/viewer/a.cpp", "demo/viewer"):
            with self.subTest(name=name):
                self.assertFalse(lint_files.in_window(name))

    def test_another_configuration_or_extension_fails_the_tree(self):
        refused = ["solver/src/a.inl", "solver/src/b.H", "solver/src/c.inc", "solver/src/d.tcc", "solver/src/e.ccm",
                   "solver/src/f.cxxm"]
        listed = [".clang-format", ".clang-tidy", "solver/.clang-tidy", "tests/.clang-format-ignore",
                  "_clang-format", "solver/src/g.cpp", "solver/src/h.c", *refused]
        found = {(finding.path, finding.check) for finding in lint_files.tree_findings(listed)}
        self.assertEqual(found, {("solver/.clang-tidy", "refused-configuration"),
                                 ("tests/.clang-format-ignore", "refused-configuration"),
                                 ("_clang-format", "refused-configuration"),
                                 *((name, "refused-extension") for name in refused)})


class SelectionFromSubdirectoryTest(unittest.TestCase):
    def test_an_absolute_path_selects_the_same_file_from_any_working_directory(self):
        source = "solver/src/arrival.h"
        covered = lint_files.cpp_files(lint_files.listed_files(REPOSITORY))
        self.assertIn(source, covered)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(REPOSITORY / "solver")
        self.assertEqual(lint_files.select(REPOSITORY, covered, [str(REPOSITORY / source)]), [source])


class ReadingTest(ScratchRepository):
    def test_the_rules_read_neither_a_byte_order_mark_nor_a_carriage_return(self):
        path = self.write("solver/src/a.cpp", "\ufeffint f();\r\n")
        self.assertEqual(lint_files.read_source(path), "int f();\n")


if __name__ == "__main__":
    unittest.main()
