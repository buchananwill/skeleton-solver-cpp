"""Tests for the review report builder: python -m unittest test_review (from this directory)."""

from __future__ import annotations

import io
import json
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

import review
import role

REVIEWER = "cpp-style-decomposition-reviewer"
DEFINITION = f".claude/agents/{REVIEWER}.md"

REGISTRY = """\
| Code | Skill | Scope | Path |
|---|---|---|---|
| RS | cpp-style | project | .claude/skills/cpp-style |
| OT | cpp-safety | project | .claude/skills/cpp-safety |
"""

SKILL = """\
# RS

- **[RS.R1 first-rule]** Do the first thing.
- **[RS.R2 second-rule]** Do the second thing.
"""

OTHER = """\
# OT

- **[OT.R1 other-rule]** Do the other thing.
"""

SOURCE = "\n".join([
    "// Copyright",
    "void Foo()",
    "{",
    "    FRow Row;",
    "    Row.Name = Name;",
    "    Rows.Add(MoveTemp(Row));",
    "}",
    "",
    "void Bar()",
    "{",
    "    DoWork(Shared.Get());",
    "}",
]) + "\n"


class ReviewCase(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / "Notes" / "meta").mkdir(parents=True)
        (self.root / "Notes" / "_schema.md").write_text("---\n---\n", encoding="utf-8")
        (self.root / "Notes" / "meta" / "ruleset-registry.md").write_text(REGISTRY, encoding="utf-8")
        for name in role.role_files(REVIEWER):
            self.write(name, f"{name} text\n")
        self.write(".claude/skills/cpp-style/SKILL.md", SKILL)
        self.write(".claude/skills/cpp-safety/SKILL.md", OTHER)
        (self.root / "Source").mkdir()
        (self.root / "Source" / "Foo.cpp").write_text(SOURCE, encoding="utf-8")
        (self.root / "Source" / "Other.cpp").write_text(SOURCE, encoding="utf-8")
        self.report = self.root / "Saved" / "Reviews" / "branch" / "cycle1-style.md"
        code, out = self.run_cli("open", "--reviewer", REVIEWER, "--receipt", self.receipt(), "--skills", "cpp-style",
                                 "--file", "Source/Foo.cpp")
        self.assertEqual(code, 0, out)

    def tearDown(self):
        self.tmp.cleanup()

    def write(self, name: str, text: str) -> None:
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")

    def receipt(self, reviewer: str = REVIEWER) -> str:
        return role.current_receipt(self.root, reviewer)

    def run_cli(self, command: str, *argv: str) -> tuple[int, str]:
        out = io.StringIO()
        with redirect_stdout(out), redirect_stderr(out):
            code = review.main(["--root", str(self.root), command, str(self.report), *argv])
        return code, out.getvalue()

    def add(self, *argv: str) -> str:
        code, out = self.run_cli("add", *argv)
        self.assertEqual(code, 0, out)
        return out.strip()

    def rendered(self) -> str:
        code, out = self.run_cli("render")
        self.assertEqual(code, 0, out)
        return self.report.read_text(encoding="utf-8")


class RefusalTests(ReviewCase):
    def refused(self, *argv: str) -> str:
        code, out = self.run_cli("add", *argv)
        self.assertEqual(code, 2, out)
        self.assertEqual(review.load(self.report)["findings"], [])
        return out

    def test_open_refuses_an_existing_draft(self):
        code, out = self.run_cli("open", "--reviewer", REVIEWER, "--receipt", self.receipt(), "--skills", "cpp-style")
        self.assertEqual(code, 2)
        self.assertIn("already exists", out)

    def test_a_missing_path_is_refused(self):
        self.assertIn("does not exist", self.refused("--at", "Source/Nope.cpp:3", "--rule", "RS.R1 first-rule"))

    def test_a_line_past_the_end_is_refused(self):
        self.assertIn("has only 12 lines", self.refused("--at", "Source/Foo.cpp:40", "--rule", "RS.R1 first-rule"))

    def test_a_misplaced_fragment_names_where_it_occurs(self):
        out = self.refused("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule", "--fragment", "Shared.Get()")
        self.assertIn("it occurs at Source/Foo.cpp: 11", out)

    def test_an_unknown_rule_is_refused(self):
        self.assertIn("RS holds no R9", self.refused("--at", "Source/Foo.cpp:4", "--rule", "RS.R9 missing-rule"))

    def test_a_wrong_label_is_refused(self):
        self.assertIn("its label is 'first-rule'", self.refused("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 wrong"))

    def test_a_rule_from_an_unloaded_skill_is_refused(self):
        self.assertIn("did not load", self.refused("--at", "Source/Foo.cpp:4", "--rule", "OT.R1 other-rule"))

    def test_a_finding_needs_a_location(self):
        self.assertIn("at least one --at", self.refused("--rule", "RS.R1 first-rule"))


class ReceiptTests(ReviewCase):
    def setUp(self):
        super().setUp()
        self.report = self.report.with_name("fresh.md")

    def open_review(self, *argv: str) -> tuple[int, str]:
        return self.run_cli("open", "--skills", "cpp-style", *argv)

    def assert_refused(self, out: str, code: int) -> None:
        self.assertEqual(code, 2, out)
        self.assertFalse(review.draft_path(self.report).exists())

    def assert_refused_saying_what_to_run(self, out: str, code: int) -> None:
        self.assert_refused(out, code)
        self.assertIn(f"python {self.root.as_posix()}/Scripts/role.py {REVIEWER}", out)

    def write_role(self, name: str) -> None:
        for file in role.role_files(name):
            self.write(file, f"{file} text\n")

    def test_a_missing_receipt_is_refused(self):
        with self.assertRaises(SystemExit) as refused:
            self.open_review("--reviewer", REVIEWER)
        self.assertEqual(refused.exception.code, 2)
        self.assertFalse(review.draft_path(self.report).exists())

    def test_a_wrong_receipt_is_refused_without_giving_the_right_one(self):
        code, out = self.open_review("--reviewer", REVIEWER, "--receipt", "000000000000")
        self.assert_refused_saying_what_to_run(out, code)
        self.assertIn("000000000000", out)
        self.assertNotIn(self.receipt(), out)

    def test_a_receipt_goes_stale_when_the_definition_changes(self):
        before = self.receipt()
        self.write(DEFINITION, "changed\n")
        code, out = self.open_review("--reviewer", REVIEWER, "--receipt", before)
        self.assert_refused_saying_what_to_run(out, code)

    def test_a_role_that_writes_no_review_is_refused_with_its_own_receipt(self):
        for name in ("cpp-verifier", "cpp-implementer"):
            with self.subTest(role=name):
                self.write_role(name)
                code, out = self.open_review("--reviewer", name, "--receipt", self.receipt(name))
                self.assert_refused(out, code)
                self.assertIn(f"{name} writes no review", out)

    def test_a_skill_the_role_does_not_load_is_refused(self):
        code, out = self.run_cli("open", "--reviewer", REVIEWER, "--receipt", self.receipt(),
                                 "--skills", "cpp-safety,review-format")
        self.assert_refused(out, code)
        self.assertIn(f"{REVIEWER} does not load cpp-safety;", out)

    def test_the_roles_whole_list_of_skills_opens(self):
        code, out = self.run_cli("open", "--reviewer", REVIEWER, "--receipt", self.receipt(),
                                 "--skills", ",".join(role.ROLE_SKILLS[REVIEWER]))
        self.assertEqual(code, 0, out)

    def test_another_roles_receipt_is_refused(self):
        self.write(".claude/agents/cpp-verifier.md", "verifier\n")
        code, out = self.open_review("--reviewer", REVIEWER, "--receipt", self.receipt("cpp-verifier"))
        self.assert_refused_saying_what_to_run(out, code)

    def test_an_unknown_reviewer_is_refused_by_name_listing_the_roles(self):
        code, out = self.open_review("--reviewer", "style", "--receipt", self.receipt())
        self.assertEqual(code, 2, out)
        self.assertIn("unknown role 'style'", out)
        self.assertIn(REVIEWER, out)
        self.assertFalse(review.draft_path(self.report).exists())

    def test_a_current_receipt_opens_and_the_report_header_records_it(self):
        current = self.receipt()
        code, out = self.open_review("--reviewer", REVIEWER, "--receipt", current)
        self.assertEqual(code, 0, out)
        self.assertIn(f"**Receipt:** {current}\n", self.rendered())


class CurationTests(ReviewCase):
    def test_only_open_checks_the_receipt(self):
        self.write(DEFINITION, "changed while the review was open\n")
        self.add("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule")
        self.assertIn("F1 Source/Foo.cpp:4", self.rendered())

    def test_a_draft_opened_without_a_receipt_is_refused_by_name_at_render(self):
        state = review.load(self.report)
        del state["receipt"]
        review.save(self.report, state)
        code, out = self.run_cli("render")
        self.assertEqual(code, 2, out)
        self.assertIn("opened without a receipt", out)
        self.assertFalse(self.report.exists())

    def test_add_numbers_and_records_new_files(self):
        self.assertEqual(self.add("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule"), "1")
        self.assertEqual(self.add("--at", "Source/Other.cpp:11", "--statement", "Leaks a raw pointer"), "2")
        self.assertEqual(review.load(self.report)["files"], ["Source/Foo.cpp", "Source/Other.cpp"])

    def test_render_numbers_contiguously_and_holds_no_retracted_text(self):
        self.add("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule", "--clause", "WITHDRAWN-CLAUSE")
        self.add("--at", "Source/Foo.cpp:11", "--rule", "RS.R2 second-rule", "--clause", "OLD-CLAUSE")
        self.add("--at", "Source/Other.cpp:4", "--rule", "RS.R1 first-rule")
        self.run_cli("withdraw", "1", "--reason", "WITHDRAWN-REASON")
        self.run_cli("revise", "2", "--clause", "new clause")
        text = self.rendered()
        self.assertIn("F1 Source/Foo.cpp:11 RS.R2 second-rule — new clause", text)
        self.assertIn("F2 Source/Other.cpp:4 RS.R1 first-rule", text)
        for leaked in ("WITHDRAWN-CLAUSE", "WITHDRAWN-REASON", "OLD-CLAUSE", "draft", "withdrawn"):
            self.assertNotIn(leaked, text)
        self.assertIn("2 findings, 0 unconfirmed", text)

    def test_revise_checks_like_add_and_keeps_history(self):
        self.add("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule")
        code, out = self.run_cli("revise", "1", "--rule", "RS.R2 wrong-label")
        self.assertEqual(code, 2, out)
        code, out = self.run_cli("revise", "1", "--at", "Source/Foo.cpp:5")
        self.assertEqual(code, 0, out)
        item = review.load(self.report)["findings"][0]
        self.assertEqual(item["at"][0]["line"], 5)
        self.assertEqual(item["history"][0]["at"][0]["line"], 4)

    def test_withdraw_needs_a_reason_and_a_standing_finding(self):
        self.add("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule")
        with self.assertRaises(SystemExit):
            self.run_cli("withdraw", "1")
        self.assertEqual(self.run_cli("withdraw", "1", "--reason", "explained elsewhere")[0], 0)
        self.assertEqual(self.run_cli("withdraw", "1", "--reason", "again")[0], 2)

    def test_merge_moves_locations_and_withdraws_the_source(self):
        self.add("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule")
        self.add("--at", "Source/Other.cpp:4", "--rule", "RS.R1 first-rule")
        code, out = self.run_cli("merge", "2", "1")
        self.assertEqual(code, 0, out)
        text = self.rendered()
        self.assertIn("F1 Source/Foo.cpp:4, Source/Other.cpp:4 RS.R1 first-rule", text)
        self.assertIn("1 findings, 0 unconfirmed", text)

    def test_rank_then_file_grouping(self):
        self.add("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule")
        self.add("--at", "Source/Other.cpp:4", "--rule", "RS.R2 second-rule")
        self.add("--at", "Source/Foo.cpp:11", "--rule", "RS.R2 second-rule")
        self.run_cli("rank", "2")
        lines = [l for l in self.rendered().splitlines() if l.startswith("F")]
        self.assertEqual([l.split()[1] for l in lines], ["Source/Other.cpp:4", "Source/Foo.cpp:4", "Source/Foo.cpp:11"])

    def test_list_shows_draft_numbers(self):
        self.add("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule")
        self.add("--at", "Source/Foo.cpp:11", "--rule", "RS.R2 second-rule")
        self.run_cli("withdraw", "1", "--reason", "x")
        code, out = self.run_cli("list")
        self.assertIn("2 Source/Foo.cpp:11 RS.R2 second-rule", out)
        self.assertIn("1 standing, 1 withdrawn or merged", out)

    def test_fragment_and_range_render(self):
        self.add("--at", "Source/Foo.cpp:4-6", "--rule", "RS.R1 first-rule", "--fragment", "MoveTemp(Row)",
                 "--clause", "fold into the call")
        self.assertIn("F1 Source/Foo.cpp:4-6 RS.R1 first-rule — `MoveTemp(Row)` fold into the call", self.rendered())


class OutputTests(ReviewCase):
    def test_unconfirmed_lists_only_flagged_findings(self):
        self.add("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule")
        self.add("--at", "Source/Foo.cpp:11", "--statement", "May dangle after the purge", "--unconfirmed")
        self.assertIn("2 findings, 1 unconfirmed", self.rendered())
        code, out = self.run_cli("unconfirmed")
        self.assertEqual(code, 0, out)
        self.assertEqual(out.strip(), "F2? Source/Foo.cpp:11 May dangle after the purge")

    def test_export_report_and_draft(self):
        self.add("--at", "Source/Foo.cpp:4", "--rule", "RS.R1 first-rule")
        self.add("--at", "Source/Foo.cpp:11", "--statement", "Wrong")
        self.run_cli("withdraw", "2", "--reason", "not wrong")
        self.rendered()
        code, out = self.run_cli("export", "--json")
        records = [json.loads(line) for line in out.splitlines()]
        self.assertEqual(records, [{"id": "F1", "locations": ["Source/Foo.cpp:4"], "rule": "RS.R1",
                                    "label": "first-rule", "statement": None, "unconfirmed": False,
                                    "clause": None}])
        code, out = self.run_cli("export", "--json", "--draft")
        self.assertEqual(len(out.splitlines()), 2)
        self.assertIn("not wrong", out)


if __name__ == "__main__":
    unittest.main()
