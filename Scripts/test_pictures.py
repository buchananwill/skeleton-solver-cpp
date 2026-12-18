"""Tests for the picture check and the page, against a stand-in for `skeleton_svg`: no C++ is run here.
`python Scripts/dev.py tooling` runs them.

The plants of headless demo decision 34 are here: a cut file, a missing file, one changed byte and a wrong exit.
"""

from __future__ import annotations

import unittest
from pathlib import Path

import pictures
from programs import Refusal
from test_support import ScratchDirectory

PICTURE = '<svg xmlns="http://www.w3.org/2000/svg">\n</svg>\n'
CASES = [pictures.Case(suite="single", name=f"case_{number}", roster="clean", title=f"case <{number}>")
         for number in range(pictures.ROSTER_COUNT)]
OTHER = pictures.Case(suite="sweep_fine", name="one", roster="-", title="one of a sweep")
DIRECTORY = "build/preset/pictures"


class FakeSvg:
    """`skeleton_svg` as decision 15 says it behaves, over a scratch tree, with faults to plant."""

    def __init__(self, root: Path):
        self.root = root
        self.text = dict.fromkeys((case.path for case in CASES), PICTURE)
        self.exits: dict[str, int] = {}

    def __call__(self, *arguments: str) -> int:
        if len(arguments) != 2:
            return pictures.USAGE
        source, output = arguments
        if source not in self.text:
            return pictures.UNREAD
        target = self.root / output
        if not target.parent.is_dir():
            return pictures.UNWRITTEN
        if self.text[source] is not None:
            target.write_bytes(self.text[source].encode())
        return self.exits.get(source, pictures.WRITTEN)


class PictureCheckTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        self.svg = FakeSvg(self.root)

    def problems(self) -> list[str]:
        pictures.empty_directory(self.root / DIRECTORY)
        return pictures.check_problems(self.svg, self.root, DIRECTORY, [*CASES, OTHER])

    def test_the_roster_drawn_and_every_exit_seen_holds(self):
        self.assertEqual(self.problems(), [])

    def test_a_cut_file_a_missing_file_and_a_wrong_exit_each_fail(self):
        first = CASES[0].path
        plants = (("a cut file", PICTURE[:20], pictures.WRITTEN, "single_case_0: wrote a file that XML does not read"),
                  ("a missing file", None, pictures.WRITTEN, "single_case_0: wrote no file"),
                  ("a wrong exit", PICTURE, pictures.UNREAD, "single_case_0: exit 1, not 0"),
                  ("another root", "<html/>", pictures.WRITTEN, "single_case_0: wrote a file whose root is html"))
        for name, text, code, expected in plants:
            with self.subTest(name=name):
                self.svg.text[first], self.svg.exits[first] = text, code
                (found,) = [problem for problem in self.problems() if problem.startswith("single_case_0")]
                self.assertTrue(found.startswith(expected), found)

    def test_a_refused_call_that_exits_wrongly_or_writes_fails(self):
        def careless(*arguments: str) -> int:
            (self.root / arguments[1]).parent.mkdir(parents=True, exist_ok=True)
            (self.root / arguments[1]).write_text(PICTURE, encoding="utf-8")
            return pictures.WRITTEN

        found = pictures.exit_problems(careless, self.root, DIRECTORY, CASES[0])
        self.assertEqual(found, ["unread input: exit 0, not 1", f"unread input: wrote {DIRECTORY}/unread.svg",
                                 "wrong usage: exit 0, not 2", f"wrong usage: wrote {DIRECTORY}/misused.svg",
                                 "unwritten output: exit 0, not 3"])

    def test_an_index_short_of_the_roster_fails(self):
        (found,) = pictures.check_problems(self.svg, self.root, DIRECTORY, CASES[1:])
        self.assertEqual(found, "the index names 92 roster cases, not 93")

    def test_one_changed_byte_and_a_missing_file_differ_from_the_reference(self):
        reference, other = self.root / "reference", self.root / "other"
        for directory in (reference, other):
            pictures.empty_directory(directory)
            for case in CASES:
                (directory / case.picture).write_bytes(PICTURE.encode())
        self.assertEqual(pictures.compare_problems(reference, other, CASES), [])
        (other / CASES[1].picture).write_bytes(PICTURE.replace("\n", " ", 1).encode())
        (other / CASES[2].picture).unlink()
        found = pictures.compare_problems(reference, other, CASES)
        self.assertEqual([problem.split(":")[0] for problem in found], ["single_case_1", "single_case_2"])


class CaseListTest(ScratchDirectory):
    def test_no_committed_index_is_refused(self):
        with self.assertRaisesRegex(Refusal, "no committed oracle"):
            pictures.read_cases(self.root)

    def test_the_index_is_read_and_a_case_of_any_suite_can_be_named(self):
        self.write(pictures.INDEX, "skeleton_index 1\ncases 2\ncase single a upstream clean A square\n"
                                   "case sweep_fine b upstream - Of a sweep\nend\n")
        cases = pictures.read_cases(self.root)
        self.assertEqual(cases[0], pictures.Case("single", "a", "clean", "A square"))
        self.assertEqual(pictures.select_cases(cases, None), cases[:1])
        self.assertEqual(pictures.select_cases(cases, "sweep_fine_b"), cases[1:])
        with self.assertRaisesRegex(Refusal, "no case named b"):
            pictures.select_cases(cases, "b")

    def test_the_page_shows_each_picture_with_its_id_title_and_roster(self):
        page = pictures.index_page(CASES[:2])
        for wanted in ("single_case_1", "case &lt;1&gt;", "(roster: clean)", 'src="single_case_1.svg"'):
            self.assertIn(wanted, page)


if __name__ == "__main__":
    unittest.main()
