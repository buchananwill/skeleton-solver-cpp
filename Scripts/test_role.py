"""Tests for the role printer: python -m unittest test_role (from this directory)."""

from __future__ import annotations

import hashlib
import io
import os
import re
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

import role

STYLE = "cpp-style-decomposition-reviewer"
SAFETY_SKILL = ".claude/skills/cpp-safety/SKILL.md"
LOAD_SENTENCE = re.compile(r"[Ll]oad the (`[^.]*?`) skills")
BACKTICKED = re.compile(r"`([a-z-]+)`")


def run_cli(*argv: str) -> tuple[int, str, str]:
    out, err = io.StringIO(), io.StringIO()
    with redirect_stdout(out), redirect_stderr(err):
        try:
            code = role.main(list(argv))
        except SystemExit as exited:
            code = exited.code
    return code, out.getvalue(), err.getvalue()


def repository_text(name: str) -> str:
    return (role.REPOSITORY / name).read_text(encoding="utf-8")


def definition_parts(name: str) -> tuple[str, str]:
    """A definition's front matter and its body."""
    _, front_matter, body = repository_text(f".claude/agents/{name}.md").split("---\n", 2)
    return front_matter, body


def skills_the_body_loads(name: str) -> tuple[str, ...]:
    sentence = LOAD_SENTENCE.search(definition_parts(name)[1])
    return tuple(BACKTICKED.findall(sentence[1])) if sentence else ()


class TableTests(unittest.TestCase):
    def test_every_name_in_the_table_has_a_file(self):
        for name in role.ROLE_SKILLS:
            for file in role.role_files(name):
                with self.subTest(file=file):
                    self.assertTrue((role.REPOSITORY / file).is_file())

    def test_every_definition_has_a_row(self):
        defined = {path.stem for path in (role.REPOSITORY / ".claude/agents").glob("*.md")}
        self.assertEqual(defined, set(role.ROLE_SKILLS))

    def test_each_row_is_the_list_in_its_definitions_body(self):
        for name, skills in role.ROLE_SKILLS.items():
            with self.subTest(role=name):
                self.assertEqual(skills, skills_the_body_loads(name))

    def test_each_definitions_description_names_the_skills_its_body_loads(self):
        for name, skills in role.ROLE_SKILLS.items():
            description = definition_parts(name)[0]
            for skill in skills:
                with self.subTest(role=name, skill=skill):
                    self.assertIn(skill, description)

    def test_the_load_sentence_reads_a_definition_as_written(self):
        self.assertEqual(skills_the_body_loads(STYLE), ("cpp-style", "low-entropy-design", "review-format"))
        self.assertEqual(skills_the_body_loads("cpp-verifier"), ())


class PrintTests(unittest.TestCase):
    def test_the_output_holds_the_definition_and_each_whole_skill_and_ends_in_the_receipt(self):
        code, out, err = run_cli(STYLE)
        self.assertEqual((code, err), (0, ""))
        for name in (f".claude/agents/{STYLE}.md", ".claude/skills/cpp-style/SKILL.md",
                     ".claude/skills/low-entropy-design/SKILL.md", ".claude/skills/review-format/SKILL.md"):
            with self.subTest(name=name):
                self.assertIn(repository_text(name), out)
        self.assertRegex(out.splitlines()[-1], r"^Receipt: [0-9a-f]{12}$")

    def test_the_style_reviewer_does_not_get_the_safety_skill(self):
        self.assertNotIn(repository_text(SAFETY_SKILL), run_cli(STYLE)[1])

    def test_the_verifier_gets_its_definition_alone(self):
        out = run_cli("cpp-verifier")[1]
        self.assertEqual(re.findall(r"^===== (.+) =====$", out, re.MULTILINE), [".claude/agents/cpp-verifier.md"])
        self.assertIn(repository_text(".claude/agents/cpp-verifier.md"), out)

    def test_the_receipt_is_a_hash_of_exactly_the_printed_text(self):
        out = run_cli(STYLE)[1]
        printed, line = out.removesuffix("\n").rsplit("\n", 1)
        digest = hashlib.sha256(f"{printed}\n".encode("utf-8")).hexdigest()
        self.assertEqual(line, f"Receipt: {digest[:12]}")

    def test_the_script_writes_the_hashed_bytes_whatever_the_consoles_encoding(self):
        ran = subprocess.run([sys.executable, str(role.REPOSITORY / "Scripts/role.py"), STYLE], capture_output=True,
                             env={**os.environ, "PYTHONIOENCODING": "ascii"})
        self.assertEqual(ran.returncode, 0, ran.stderr)
        printed, line = ran.stdout.removesuffix(b"\n").rsplit(b"\n", 1)
        self.assertFalse(printed.isascii())
        digest = hashlib.sha256(printed + b"\n").hexdigest()
        self.assertEqual(line.decode(), f"Receipt: {digest[:12]}")

    def test_the_receipt_option_prints_that_hash_alone(self):
        code, out, err = run_cli(STYLE, "--receipt")
        self.assertEqual((code, err), (0, ""))
        self.assertEqual(f"Receipt: {out.strip()}", run_cli(STYLE)[1].splitlines()[-1])
        self.assertEqual(len(out.splitlines()), 1)

    def test_each_role_has_its_own_receipt(self):
        receipts = {run_cli(name, "--receipt")[1] for name in role.ROLE_SKILLS}
        self.assertEqual(len(receipts), len(role.ROLE_SKILLS))


class RefusalTests(unittest.TestCase):
    def assert_refused_listing_roles(self, *argv: str, named: str) -> None:
        code, out, err = run_cli(*argv)
        self.assertEqual((code, out), (2, ""))
        self.assertIn(named, err)
        for name in role.ROLE_SKILLS:
            self.assertIn(name, err)

    def test_an_unknown_role_is_refused_by_name_listing_the_roles(self):
        self.assert_refused_listing_roles("cpp-lead", named="'cpp-lead'")

    def test_the_receipt_option_refuses_an_unknown_role_the_same_way(self):
        self.assert_refused_listing_roles("cpp-lead", "--receipt", named="'cpp-lead'")

    def test_the_receipt_option_without_a_role_is_refused_with_the_usage(self):
        self.assert_refused_listing_roles("--receipt", named="usage")

    def test_no_arguments_and_too_many_are_refused_with_the_usage(self):
        self.assert_refused_listing_roles(named="usage")
        self.assert_refused_listing_roles(STYLE, "extra", named="usage")


class ReceiptTests(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        names = {*role.role_files(STYLE), SAFETY_SKILL}
        for name in names:
            self.write(name, f"{name}\nfirst\nsecond\n")
        self.before = role.current_receipt(self.root, STYLE)

    def write(self, name: str, text: str) -> None:
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode("utf-8"))

    def test_a_change_to_the_definition_or_any_skill_makes_it_stale(self):
        for name in role.role_files(STYLE):
            with self.subTest(name=name):
                original = (self.root / name).read_bytes()
                self.write(name, f"{name}\nfirst\nchanged\n")
                self.assertNotEqual(role.current_receipt(self.root, STYLE), self.before)
                (self.root / name).write_bytes(original)
                self.assertEqual(role.current_receipt(self.root, STYLE), self.before)

    def test_a_change_to_a_skill_the_role_does_not_need_leaves_it_alone(self):
        self.write(SAFETY_SKILL, "changed\n")
        self.assertEqual(role.current_receipt(self.root, STYLE), self.before)

    def test_line_endings_do_not_change_it(self):
        for name in role.role_files(STYLE):
            self.write(name, f"{name}\r\nfirst\r\nsecond\r\n")
        self.assertEqual(role.current_receipt(self.root, STYLE), self.before)

    def test_a_file_the_role_needs_being_gone_is_refused_naming_it(self):
        (self.root / ".claude/skills/cpp-style/SKILL.md").unlink()
        with self.assertRaisesRegex(role.RoleError, "needs .claude/skills/cpp-style/SKILL.md"):
            role.current_receipt(self.root, STYLE)

    def test_a_file_that_is_not_utf8_is_refused_naming_it(self):
        (self.root / ".claude/skills/cpp-style/SKILL.md").write_bytes(b"\xff\n")
        with self.assertRaisesRegex(role.RoleError, "needs .claude/skills/cpp-style/SKILL.md, which is not UTF-8"):
            role.current_receipt(self.root, STYLE)


if __name__ == "__main__":
    unittest.main()
