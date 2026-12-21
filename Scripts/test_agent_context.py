"""Regression checks for agent guidance and change selection. `python Scripts/dev.py tooling` runs them."""

import contextlib
import io
import json
import os
import shutil
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import agent_context
import dev
import lint_files
import programs
from toolchains import REPOSITORY, Verdict

SOURCE = "solver/src/arrival.h"
SETTINGS = ".claude/settings.json"
AGENT = ".claude/agents/cpp-verifier.md"
LINK = "(./.claude/agents/cpp-verifier.md)"


def copied_guidance(folder: str) -> Path:
    root = Path(folder).resolve()
    for name in ("AGENTS.md", "CLAUDE.md", "Notes/_index.md", "Notes/_schema.md"):
        (root / name).parent.mkdir(exist_ok=True)
        shutil.copyfile(REPOSITORY / name, root / name)
    for name in ("agents", "hooks", "skills"):
        shutil.copytree(REPOSITORY / ".claude" / name, root / ".claude" / name)
    shutil.copyfile(REPOSITORY / SETTINGS, root / SETTINGS)
    return root


def rewritten(path: Path, old: str, new: str) -> None:
    text = path.read_text(encoding="utf-8")
    assert old in text, f"{old!r} is not in {path}"
    path.write_text(text.replace(old, new), encoding="utf-8")


def edited_settings(root: Path, edit) -> None:
    path = root / SETTINGS
    settings = json.loads(path.read_text(encoding="utf-8"))
    edit(settings)
    path.write_text(json.dumps(settings), encoding="utf-8")


class GuidanceTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = copied_guidance(folder.name)

    def test_the_repository_guidance_has_no_finding(self):
        self.assertEqual(agent_context.findings(self.root), [])

    def test_missing_skill_and_unlinked_role(self):
        (self.root / ".claude/skills/cpp-style/SKILL.md").unlink()
        rewritten(self.root / "AGENTS.md", LINK, "")
        self.assertEqual(agent_context.findings(self.root), ["AGENTS.md missing link to .claude/agents/cpp-verifier.md",
                                                            "missing .claude/skills/cpp-style/SKILL.md"])

    def test_a_header_needs_the_name_and_a_description_with_text(self):
        invalid = [f"invalid name or description in {AGENT}"]
        agent = self.root / AGENT
        original = agent.read_text(encoding="utf-8")
        description = next(line for line in original.splitlines() if line.startswith("description:"))
        for header in ("description:", "description: >\n", "description: |\n\n"):
            with self.subTest(header=header):
                agent.write_text(original.replace(description + "\n", header + "\n"), encoding="utf-8")
                self.assertEqual(agent_context.findings(self.root), invalid)
        agent.write_text(original.replace("name: cpp-verifier", "name: other"), encoding="utf-8")
        self.assertEqual(agent_context.findings(self.root), invalid)
        agent.write_text(original.split("---", 2)[2], encoding="utf-8")
        self.assertEqual(agent_context.findings(self.root), invalid)

    def test_a_block_description_with_text_passes(self):
        skill = self.root / ".claude/skills/journal/SKILL.md"
        self.assertIn("description: >\n  ", skill.read_text(encoding="utf-8"))
        self.assertEqual(agent_context.findings(self.root), [])

    def test_each_denial_is_required(self):
        for denial in agent_context.DENIALS:
            with self.subTest(denial=denial):
                shutil.copyfile(REPOSITORY / SETTINGS, self.root / SETTINGS)
                edited_settings(self.root, lambda settings: settings["permissions"]["deny"].remove(denial))
                self.assertEqual(agent_context.findings(self.root), [f"missing denial {denial}"])

    def test_a_hook_needs_its_file_and_a_matcher_that_selects_both_edit_tools(self):
        registration = "missing hook or registration for .claude/hooks/format-cpp.py"
        for matcher in ("Read", "Write", "Edit", "NoSuch"):
            with self.subTest(matcher=matcher):
                shutil.copyfile(REPOSITORY / SETTINGS, self.root / SETTINGS)
                edited_settings(self.root, lambda settings: settings["hooks"]["PostToolUse"][0].update(matcher=matcher))
                self.assertEqual(agent_context.findings(self.root), [registration,
                                                                    registration.replace("format-cpp", "check-notes-schema")])
        shutil.copyfile(REPOSITORY / SETTINGS, self.root / SETTINGS)
        (self.root / ".claude/hooks/format-cpp.py").unlink()
        self.assertEqual(agent_context.findings(self.root), [registration])

    def test_a_link_into_the_retired_tree_is_refused_in_any_case(self):
        for spelling in ("ue-src", "UE-SRC", "Ue-Src"):
            with self.subTest(spelling=spelling):
                target = self.root / spelling / "notes.md"
                target.parent.mkdir(exist_ok=True)
                target.write_text("x", encoding="utf-8")
                guide = self.root / "AGENTS.md"
                original = guide.read_text(encoding="utf-8")
                guide.write_text(original + f"\n[x](./{spelling}/notes.md)\n", encoding="utf-8")
                self.assertEqual(agent_context.findings(self.root), [f"invalid local link {spelling}/notes.md"])
                guide.write_text(original, encoding="utf-8")
                shutil.rmtree(self.root / spelling)

    def test_a_link_out_of_the_root_is_refused(self):
        guide = self.root / "AGENTS.md"
        guide.write_text(guide.read_text(encoding="utf-8") + "\n[x](./../outside.md)\n", encoding="utf-8")
        self.assertEqual(agent_context.findings(self.root), ["invalid local link ../outside.md"])

    def run_check(self, root: Path, home: Path) -> tuple[int, str]:
        printed = io.StringIO()
        with contextlib.redirect_stdout(printed):
            return agent_context.check(root, home), printed.getvalue()

    def test_findings_end_fail_and_report_the_user_skills(self):
        (self.root / ".claude/skills/cpp-style/SKILL.md").unlink()
        home = self.root / "home"
        skill = home / ".claude/skills/arc-lead/SKILL.md"
        skill.parent.mkdir(parents=True)
        skill.write_text("x", encoding="utf-8")
        code, printed = self.run_check(self.root, home)
        self.assertEqual(code, Verdict.FAIL.value)
        self.assertIn("missing .claude/skills/cpp-style/SKILL.md", printed)
        self.assertIn(f"arc-lead: {skill}", printed)
        self.assertIn("spec-fidelity: unavailable for roles requiring this skill", printed)

    def test_clean_guidance_ends_pass(self):
        self.assertEqual(self.run_check(self.root, self.root / "home")[0], Verdict.PASS.value)

    def test_unreadable_guidance_ends_incomplete(self):
        (self.root / SETTINGS).write_text("{", encoding="utf-8")
        code, printed = self.run_check(self.root, self.root / "home")
        self.assertEqual(code, Verdict.INCOMPLETE.value)
        self.assertIn("cannot read agent guidance", printed)
        (self.root / "AGENTS.md").unlink()
        self.assertEqual(self.run_check(self.root, self.root / "home")[0], Verdict.INCOMPLETE.value)
        shutil.copyfile(REPOSITORY / "AGENTS.md", self.root / "AGENTS.md")
        edited_settings(self.root, lambda settings: settings.pop("hooks"))
        self.assertEqual(self.run_check(self.root, self.root / "home")[0], Verdict.INCOMPLETE.value)


class ValidateChangesTest(unittest.TestCase):
    """validate-changes with git's three listings and every check it may select replaced."""

    def validate(self, unstaged=(), staged=(), untracked=()):
        listings = {"diff": unstaged, "--cached": staged, "ls-files": untracked}
        calls = []

        def git(_root, *arguments):
            calls.append(arguments)
            key = "--cached" if "--cached" in arguments else arguments[0]
            return "".join(f"{name}\0" for name in listings[key])

        self.git_calls = calls
        self.tools = mock.Mock()
        patches = {"agent_operation": mock.Mock(return_value=Verdict.PASS),
                   "check_operation": mock.Mock(return_value=Verdict.PASS),
                   "lint_and_report": mock.Mock(return_value=Verdict.PASS),
                   "tooling_operation": mock.Mock(return_value=Verdict.PASS)}
        self.mocks = {name: mock.patch.object(dev, name, patch).start() for name, patch in patches.items()}
        self.addCleanup(mock.patch.stopall)
        mock.patch.object(dev.programs, "git", side_effect=git).start()
        self.notes = mock.patch.object(dev.programs, "stream", return_value=0).start()
        self.sources = mock.patch.object(dev.gate_checks, "source_findings", return_value=[]).start()
        self.reported = mock.patch.object(dev.lint, "report_findings", return_value=Verdict.PASS).start()
        return dev.validate_operation(self.tools, [])

    def test_guidance_is_always_checked_and_an_unrelated_change_selects_nothing_else(self):
        self.assertEqual(self.validate(untracked=["README.txt"]), Verdict.PASS)
        self.mocks["agent_operation"].assert_called_once()
        for name in ("check_operation", "lint_and_report", "tooling_operation"):
            self.mocks[name].assert_not_called()
        self.notes.assert_not_called()
        self.reported.assert_not_called()

    def test_the_index_the_worktree_and_new_files_are_all_listed_without_the_retired_tree(self):
        self.validate(unstaged=["Notes/a.md"], staged=["Scripts/b.py"], untracked=["Scripts/c.py"])
        self.assertEqual(len(self.git_calls), 3)
        self.assertTrue(all(":(exclude,top)ue-src" in call for call in self.git_calls))
        self.assertEqual([("--cached" in call) for call in self.git_calls], [False, True, False])
        self.notes.assert_called_once()
        self.mocks["tooling_operation"].assert_called_once_with(self.tools, [])

    def test_changed_cpp_is_linted_by_absolute_path_with_the_source_checks_and_a_failure_is_the_verdict(self):
        result = self.validate(staged=[SOURCE, "solver/src/deleted.cpp"])
        self.assertEqual(result, Verdict.PASS)
        lint = self.mocks["lint_and_report"]
        lint.assert_called_once()
        self.assertEqual(lint.call_args.args, (self.tools, [str(REPOSITORY / SOURCE)]))
        self.assertIs(lint.call_args.kwargs["unwaivable"].func, dev.gate_checks.source_findings)
        self.mocks["lint_and_report"].return_value = Verdict.FAIL
        self.assertEqual(dev.validate_operation(self.tools, []), Verdict.FAIL)
        self.mocks["agent_operation"].return_value = Verdict.INCOMPLETE
        self.mocks["lint_and_report"].return_value = Verdict.PASS
        self.assertEqual(dev.validate_operation(self.tools, []), Verdict.INCOMPLETE)

    def test_a_deleted_cpp_file_alone_still_runs_the_source_checks_and_never_a_whole_tree_lint(self):
        self.assertEqual(self.validate(unstaged=["solver/src/deleted.cpp"]), Verdict.PASS)
        self.mocks["lint_and_report"].assert_not_called()
        self.sources.assert_called_once_with(REPOSITORY)
        self.reported.assert_called_once()
        self.mocks["check_operation"].assert_not_called()

    def test_a_deleted_cpp_file_with_a_finding_fails(self):
        self.validate(unstaged=["solver/src/deleted.cpp"])
        self.assertEqual(self.reported.call_args.args[0].findings, [])
        found = lint_files.Finding("solver/src/x.cpp", 1, "rule", "message")
        self.sources.return_value = [found]
        self.reported.side_effect = lambda report: Verdict.FAIL if report.findings else Verdict.PASS
        self.assertEqual(dev.validate_operation(self.tools, []), Verdict.FAIL)

    def test_a_change_to_a_lint_input_runs_the_whole_check(self):
        for name in lint_files.LINT_INPUTS:
            with self.subTest(name=name):
                self.assertEqual(self.validate(unstaged=[name]), Verdict.PASS)
                self.mocks["check_operation"].assert_called_once_with(self.tools, [])
                self.mocks["lint_and_report"].assert_not_called()
                mock.patch.stopall()

    def test_a_file_staged_and_changed_again_is_refused_naming_it(self):
        with self.assertRaises(programs.Refusal) as refusal:
            self.validate(unstaged=["Scripts/a.py", "Notes/b.md"], staged=["Scripts/a.py", "Scripts/c.py"])
        self.assertIn("Scripts/a.py", str(refusal.exception))
        self.assertNotIn("Scripts/c.py", str(refusal.exception))

    def test_selection_by_absolute_path_works_from_a_subdirectory(self):
        covered = lint_files.cpp_files(lint_files.listed_files(REPOSITORY))
        self.assertIn(SOURCE, covered)
        before = Path.cwd()
        self.addCleanup(os.chdir, before)
        os.chdir(REPOSITORY / "solver")
        self.assertEqual(lint_files.select(REPOSITORY, covered, [str(REPOSITORY / SOURCE)]), [SOURCE])


if __name__ == "__main__":
    unittest.main()
