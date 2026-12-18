"""Tests for the scan that every text rule and source check reads through. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import unittest

import lint_source
import test_support

HUGE = 100_000


class ScanTest(unittest.TestCase):
    def test_blanks_comments_and_literals_but_keeps_include_paths_and_digit_separators(self):
        source = lint_source.scan(
            '#include "a.h"\nint x = 1\'000; // new\n/* delete\n */ auto y = R"(float)" \'n\';\n')
        self.assertEqual(source.code,
                         '#include "a.h"\nint x = 1\'000;       \n         \n    auto y = R"       " \' \';\n')
        self.assertEqual(source.comments, [(30, "// new"), (37, "/* delete\n */")])

    def test_comments_and_literal_contents_are_blanked_and_include_paths_kept(self):
        source = lint_source.scan('#include "a/b.h"\nint x = f("s"); // c\nauto r = R"d(x\n)d"; /* y */\n')
        self.assertEqual(source.code, '#include "a/b.h"\nint x = f(" ");     \nauto r = R"   \n  ";        \n')
        self.assertEqual(source.uncommented, '#include "a/b.h"\nint x = f("s");     \nauto r = R"d(x\n)d";        \n')

    def test_a_comment_is_reported_with_the_offset_it_starts_at(self):
        source = lint_source.scan("a\n// b\nc /* d\ne */\n")
        self.assertEqual(source.comments, [(2, "// b"), (9, "/* d\ne */")])

    def test_splicing_removes_each_continuation_and_keeps_where_each_offset_stood(self):
        text = "ab\\\ncd\\ \t\n\\\nXY"
        spliced = lint_source.splice(text)
        self.assertEqual(spliced.text, "abcdXY")
        self.assertEqual([spliced.original_offset(offset) for offset in range(6)],
                         [text.index(letter) for letter in "abcdXY"])

    def test_a_continuation_within_a_raw_literal_is_not_spliced(self):
        for text, spliced in (('R"(a)\\\n" x)" y\\\nz', 'R"(a)\\\n" x)" yz'),
                              ('R\\\n"d(a\\\nb)d" c\\\nd', 'R"d(a\\\nb)d" cd'),
                              ('R"(a\\\nb', 'R"(a\\\nb'),
                              ('// R"(\na\\\nb', '// R"(\nab')):
            with self.subTest(text=text):
                self.assertEqual(lint_source.splice(text).text, spliced)
        spliced = lint_source.splice('R"(\\\n)" a\\\nbc')
        self.assertEqual(spliced.original_offset(spliced.text.index("c")), len('R"(\\\n)" a\\\nb'))

    def test_a_comment_is_one_line_in_the_view_that_translation_reads(self):
        source = lint_source.scan("#/*\n*/ pragma x\nint y; // z\n")
        self.assertEqual(lint_source.without_comment_breaks(source.code, source.comments),
                         "#      pragma x\nint y;     \n")

    def test_a_comment_or_raw_literal_never_closed_runs_to_the_end(self):
        self.assertEqual(lint_source.scan("a /* b\nc;").code, "a     \n  ")
        self.assertEqual(lint_source.scan('a R"x(b\nc;').code, 'a R"   \n  ')

    def test_the_line_finder_agrees_with_counting_at_every_offset(self):
        text = "a\n\nbc\n\n\nd"
        line_at = lint_source.line_finder(text)
        self.assertEqual([line_at(offset) for offset in range(len(text) + 1)],
                         [text.count("\n", 0, offset) + 1 for offset in range(len(text) + 1)])


def probes(size: int) -> list[str]:
    return ['R"(' * size, "/*" * size, "// a\n" * size, '"" ' * size, "'a' " * size, '#include "a"\n' * size,
            "/* a */ " * size, '"a" ' * size + "\n", "\\\n" * size, "1'2" * size, 'R"()" ' * size,
            'R"()\\\n" ' * size]


class HostileTextTest(unittest.TestCase):
    def test_a_scan_takes_time_in_proportion_to_the_text(self):
        test_support.assert_scanned_in_linear_time(self, probes, HUGE, lint_source.translate)


if __name__ == "__main__":
    unittest.main()
