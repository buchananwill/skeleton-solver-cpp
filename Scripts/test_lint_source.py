"""Tests for the scan that every text rule and source check reads through. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import unittest

import lint_source
import test_support

HUGE = 100_000


class ScanTest(unittest.TestCase):
    def test_comments_and_literal_contents_are_blanked_and_include_paths_kept(self):
        source = lint_source.scan('#include "a/b.h"\nint x = f("s"); // c\nauto r = R"d(x\n)d"; /* y */\n')
        self.assertEqual(source.code, '#include "a/b.h"\nint x = f(" ");     \nauto r = R"   \n  ";        \n')
        self.assertEqual(source.uncommented, '#include "a/b.h"\nint x = f("s");     \nauto r = R"d(x\n)d";        \n')

    def test_a_comment_is_reported_with_the_line_it_starts_on(self):
        source = lint_source.scan("a\n// b\nc /* d\ne */\n")
        self.assertEqual(source.comments, [(2, "// b"), (3, "/* d\ne */")])

    def test_a_comment_or_raw_literal_never_closed_runs_to_the_end(self):
        self.assertEqual(lint_source.scan("a /* b\nc;").code, "a     \n  ")
        self.assertEqual(lint_source.scan('a R"x(b\nc;').code, 'a R"   \n  ')

    def test_the_line_finder_agrees_with_counting_at_every_offset(self):
        text = "a\n\nbc\n\n\nd"
        line_at = lint_source.line_finder(text)
        self.assertEqual([line_at(offset) for offset in range(len(text) + 1)],
                         [lint_source.line_of(text, offset) for offset in range(len(text) + 1)])


class HostileTextTest(unittest.TestCase):
    def test_a_scan_takes_time_in_proportion_to_the_text(self):
        probes = ['R"(' * HUGE, "/*" * HUGE, "// a\n" * HUGE, '"" ' * HUGE, "'a' " * HUGE, '#include "a"\n' * HUGE,
                  "/* a */ " * HUGE, '"a" ' * HUGE + "\n", "\\\n" * HUGE, "1'2" * HUGE]
        test_support.assert_scanned_in_linear_time(self, probes, lint_source.scan)


if __name__ == "__main__":
    unittest.main()
