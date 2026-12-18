"""Tests for judging a test run. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import unittest

import judging
from judging import LEAK_TEXT, CaseState, ReportedCase
from programs import Refusal
from test_support import ScratchDirectory, report_xml

GREEN = ReportedCase("", CaseState.RAN, ())
RED_NAME = "skeleton.suite.broken"
ISSUE = "Notes/ISSUE-broken.md"


def case(name: str, **changes) -> ReportedCase:
    return GREEN._replace(name=name, **changes)


class ManifestTest(unittest.TestCase):
    def test_names_comments_and_known_reds_are_read_in_order(self):
        text = "# all\n\nskeleton.a.one\nskeleton.a.two.row  # trailing\n skeleton.b.three known_red Notes/x.md\n"
        self.assertEqual(judging.parse_manifest(text),
                         {"skeleton.a.one": None, "skeleton.a.two.row": None, "skeleton.b.three": "Notes/x.md"})

    def test_what_is_not_a_test_line_is_refused_with_its_number(self):
        cases = (("skeleton.a\n", "not a test line"), ("a.b.c\n", "not a test line"),
                 ("skeleton.A.b\n", "not a test line"), ("skeleton.a.b known_red\n", "not a test line"),
                 ("skeleton.a.b red x\n", "not a test line"), ("skeleton.a.b\nskeleton.a.b\n", "2: skeleton.a.b is listed"))
        for text, reason in cases:
            with self.subTest(text=text), self.assertRaisesRegex(Refusal, reason):
                judging.parse_manifest(text)


class SelectionTest(unittest.TestCase):
    def test_a_filter_is_leading_components_and_never_a_prefix_of_one(self):
        names = ["skeleton.a.b", "skeleton.a.b.row", "skeleton.a.bc", "skeleton.a", "skeleton.c.b"]
        self.assertEqual(judging.select("skeleton.a.b", names), ["skeleton.a.b", "skeleton.a.b.row"])
        self.assertEqual(judging.select("skeleton.a", names), names[:4])
        self.assertEqual(judging.select(None, names), names)
        self.assertEqual(judging.select("skeleton.d", names), [])

    def test_a_filter_that_is_not_components_is_refused(self):
        for bad in ("", "skeleton.", "a.b", "skeleton.a*", "skeleton.A", "-x"):
            with self.subTest(bad=bad), self.assertRaises(Refusal):
                judging.require_filter(bad)
        judging.require_filter("skeleton")

    def test_the_suite_is_the_first_two_components(self):
        self.assertEqual(judging.suite_of("skeleton.a.b.row"), "skeleton.a")


class ListAndReportTest(ScratchDirectory):
    def test_the_executables_list_gives_full_names_without_its_comments(self):
        output = "Running main() from x\nskeleton.a.\n  one\n  two.row  # note\nskeleton.b.  # TypeParam = int\n  DISABLED_c\n"
        self.assertEqual(judging.listed_names(output), ["skeleton.a.one", "skeleton.a.two.row", "skeleton.b.DISABLED_c"])

    def test_a_report_gives_each_case_its_failures_skip_and_run(self):
        text = report_xml("skeleton.a", '<testcase name="ok" status="run" result="completed"/>'
                           '<testcase name="bad" status="run" result="completed"><failure message="m"/></testcase>'
                           '<testcase name="skip" status="run" result="skipped"><skipped/></testcase>'
                           '<testcase name="off" status="notrun" result="suppressed"/>')
        self.assertEqual(judging.parse_report(text), [
            ReportedCase("skeleton.a.ok", CaseState.RAN, ()), ReportedCase("skeleton.a.bad", CaseState.RAN, ("m",)),
            ReportedCase("skeleton.a.skip", CaseState.SKIPPED, ()),
            ReportedCase("skeleton.a.off", CaseState.NOT_RUN, ())])

    def test_every_report_is_read_and_an_unreadable_one_is_a_problem(self):
        self.write("one.xml", report_xml("skeleton.a", '<testcase name="x" status="run"/>'))
        self.write("two.xml", "<testsuites")
        cases, problems = judging.read_reports(self.root)
        self.assertEqual([each.name for each in cases], ["skeleton.a.x"])
        self.assertEqual(len(problems), 1)
        self.assertTrue(problems[0].startswith("two.xml cannot be read"))

    def test_old_reports_are_deleted_and_nothing_else(self):
        self.write("old.xml", "<x/>")
        self.write("old.xml.pending", "<x/>")
        self.write("keep.txt", "k")
        judging.clear_reports(self.root)
        self.assertEqual(sorted(path.name for path in self.root.iterdir()), ["keep.txt"])


class JudgementTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        self.write(ISSUE, f"# {RED_NAME}\n")
        self.write("Notes/core/ISSUE-other.md", "nothing\n")
        self.manifest = {"skeleton.suite.one": None, "skeleton.suite.two": None, RED_NAME: ISSUE}
        self.listed = list(self.manifest)
        self.reported = [case("skeleton.suite.one"), case("skeleton.suite.two"), case(RED_NAME, failures=("x",))]

    def judge(self, filter_=None, manifest=None, listed=None, reported=None) -> judging.Judgement:
        manifest = manifest or self.manifest
        return judging.judge(self.root, manifest, judging.select(filter_, manifest),
                             judging.select(filter_, listed or self.listed), reported or self.reported)

    def problems(self, **arguments) -> list[str]:
        return list(self.judge(**arguments).problems)

    def test_a_run_holds_with_the_count_passed_and_the_red_names(self):
        self.assertEqual(self.judge(), judging.Judgement(2, (RED_NAME,), ()))

    def test_a_filter_judges_only_the_names_it_selects(self):
        judgement = self.judge("skeleton.suite.one", listed=["skeleton.suite.one"],
                               reported=[case("skeleton.suite.one")])
        self.assertEqual(judgement, judging.Judgement(1, (), ()))

    def test_a_missing_report_is_a_problem_and_never_a_known_red(self):
        problems = self.problems(reported=self.reported[:1])
        self.assertEqual(problems, ["no report: skeleton.suite.two", f"no report: {RED_NAME}"])

    def test_names_must_agree_among_manifest_list_and_reports(self):
        cases = (
            ({"listed": self.listed[:2]}, [f"in the manifest, not in the executable: {RED_NAME}"]),
            ({"listed": [*self.listed, "skeleton.suite.extra"]},
             ["in the executable, not in the manifest: skeleton.suite.extra"]),
            ({"listed": [*self.listed, self.listed[0]]},
             ["named twice in the executable's list: skeleton.suite.one"]),
            ({"reported": [*self.reported, case("skeleton.suite.surplus")]},
             ["reported, not in the manifest: skeleton.suite.surplus"]),
            ({"reported": [*self.reported, self.reported[0]]}, ["reported twice: skeleton.suite.one"]))
        for arguments, expected in cases:
            with self.subTest(expected=expected):
                self.assertEqual(self.problems(**arguments), expected)

    def test_an_unmarked_test_that_fails_skips_or_did_not_run_is_a_problem(self):
        cases = ((case("skeleton.suite.one", failures=("boom",)), "skeleton.suite.one: failed: boom"),
                 (case("skeleton.suite.one", state=CaseState.SKIPPED), "skeleton.suite.one: skipped"),
                 (case("skeleton.suite.one", state=CaseState.NOT_RUN), "skeleton.suite.one: did not run"))
        for changed, expected in cases:
            with self.subTest(expected=expected):
                self.assertEqual(self.problems(reported=[changed, *self.reported[1:]]), [expected])

    def test_a_leak_fails_marked_or_not(self):
        for name in ("skeleton.suite.one", RED_NAME):
            with self.subTest(name=name):
                leaked = [case(name, failures=(LEAK_TEXT,)) if each.name == name else each for each in self.reported]
                self.assertEqual(self.problems(reported=leaked), [f"{name}: leaked the floating-point environment"])

    def test_a_known_red_must_fail_and_have_a_note_that_names_it(self):
        passing = [*self.reported[:2], case(RED_NAME)]
        self.assertEqual(self.problems(reported=passing), [f"{RED_NAME}: a known red that passes"])
        other = "Notes/core/ISSUE-other.md"
        unnamed = self.manifest | {RED_NAME: other}
        self.assertEqual(self.problems(manifest=unnamed), [f"{RED_NAME}: {other} does not name it"])

    def test_a_note_that_is_no_issue_note_of_the_notes_tree_is_refused(self):
        self.write("ISSUE-out.md", f"{RED_NAME}\n")
        self.write("Notes/plain.md", f"{RED_NAME}\n")
        for issue in ("Notes/ISSUE-missing.md", "../outside.md", "Notes/plain.md", "Notes/../ISSUE-out.md"):
            with self.subTest(issue=issue):
                self.assertEqual(self.problems(manifest=self.manifest | {RED_NAME: issue}),
                                 [f"{RED_NAME}: no issue note at {issue}"])

    def test_a_note_names_the_test_as_a_whole_name_only(self):
        for text, holds in ((f"see {RED_NAME}.\n", True), (f"`{RED_NAME}`", True), (f"{RED_NAME}_two\n", False),
                            (f"{RED_NAME}.row\n", False), (f"x{RED_NAME}\n", False)):
            with self.subTest(text=text):
                self.write(ISSUE, text)
                self.assertEqual(self.problems(), [] if holds else [f"{RED_NAME}: {ISSUE} does not name it"])

    def test_an_issue_note_that_cannot_be_read_is_a_problem(self):
        (self.root / ISSUE).write_bytes(b"\xff\xfe")
        self.assertEqual(len(self.problems()), 1)
        self.assertTrue(self.problems()[0].startswith(f"{RED_NAME}: {ISSUE} cannot be read"))

    def test_a_disabled_test_fails(self):
        manifest = {"skeleton.suite.one": None}
        problems = self.problems(manifest=manifest, listed=["skeleton.suite.one", "skeleton.suite.DISABLED_x"],
                                 reported=[case("skeleton.suite.one")])
        self.assertIn("disabled: skeleton.suite.DISABLED_x", problems)


if __name__ == "__main__":
    unittest.main()
