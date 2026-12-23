"""Regression checks for agent guidance and change selection. `python Scripts/dev.py tooling` runs them."""

import contextlib
import io
import json
import shutil
import unittest
from pathlib import Path
from unittest import mock

import agent_context
import dev
import lint_files
import programs
from test_support import ScratchDirectory
from toolchains import REPOSITORY
from verdicts import Verdict

SOURCE = "solver/src/arrival.h"
SETTINGS = ".claude/settings.json"
GUIDE = "AGENTS.md"
AGENT = ".claude/agents/cpp-verifier.md"
FORMAT_HOOK = ".claude/hooks/format-cpp.py"
INVALID_HEADER = f"invalid name or description in {AGENT}"
NOTES_HOOK_MISSING = "missing hook or registration for .claude/hooks/check-notes-schema.py"
FORMAT_HOOK_MISSING = "missing hook or registration for .claude/hooks/format-cpp.py"


def copy_guidance(root: Path) -> Path:
    resolved = root.resolve()
    for name in (GUIDE, "CLAUDE.md", "Notes/_index.md", "Notes/_schema.md"):
        (resolved / name).parent.mkdir(exist_ok=True)
        shutil.copyfile(REPOSITORY / name, resolved / name)
    for name in ("agents", "hooks", "rules", "skills"):
        shutil.copytree(REPOSITORY / ".claude" / name, resolved / ".claude" / name)
    shutil.copyfile(REPOSITORY / SETTINGS, resolved / SETTINGS)
    return resolved


class GuidanceTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        self.root = copy_guidance(self.root)

    def restore(self, name: str) -> None:
        shutil.copyfile(REPOSITORY / name, self.root / name)

    def edit_settings(self, edit) -> None:
        """The repository's settings, edited."""
        settings = json.loads((REPOSITORY / SETTINGS).read_text(encoding="utf-8"))
        edit(settings)
        (self.root / SETTINGS).write_text(json.dumps(settings), encoding="utf-8")

    def set_matchers(self, matcher: str | None) -> None:
        def edit(settings):
            for group in settings["hooks"]["PostToolUse"]:
                if matcher is None:
                    group.pop("matcher", None)
                else:
                    group["matcher"] = matcher

        self.edit_settings(edit)

    def add_to_guide(self, text: str) -> None:
        guide = self.root / GUIDE
        guide.write_text(guide.read_text(encoding="utf-8") + text, encoding="utf-8")

    def write_agent(self, header: str) -> None:
        (self.root / AGENT).write_text(f"---\n{header}---\nbody\n", encoding="utf-8")

    def run_check(self) -> tuple[Verdict, str]:
        printed = io.StringIO()
        with contextlib.redirect_stdout(printed):
            return agent_context.check(self.root), printed.getvalue()

    def test_the_repository_guidance_has_no_finding(self):
        self.assertEqual(agent_context.findings(self.root), [])

    def test_missing_skill_and_unlinked_role(self):
        (self.root / ".claude/skills/cpp-style/SKILL.md").unlink()
        guide = self.root / GUIDE
        guide.write_text(guide.read_text(encoding="utf-8").replace(f"(./{AGENT})", ""), encoding="utf-8")
        self.assertEqual(agent_context.findings(self.root), ["AGENTS.md missing link to .claude/agents/cpp-verifier.md",
                                                            "missing .claude/skills/cpp-style/SKILL.md"])

    def test_a_description_with_text_passes(self):
        for description in ("description: text\n", 'description: "text"\n', "description: >\n  text\n",
                            "description: |-\n  text\n  more\n", "description:\n  text\n",
                            "description: >2\n   text\n"):
            with self.subTest(description=description):
                self.write_agent(f"name: cpp-verifier\n{description}")
                self.assertEqual(agent_context.findings(self.root), [])

    def test_a_header_without_the_name_or_description_text_is_invalid(self):
        headers = ("name: cpp-verifier\ndescription:\n", "name: cpp-verifier\ndescription: >\n",
                   "name: cpp-verifier\ndescription: |\n\n", 'name: cpp-verifier\ndescription: ""\n',
                   "name: cpp-verifier\ndescription: ''\n", "name: cpp-verifier\ndescription: # note\n",
                   "name: cpp-verifier\ndescription: >2\n", "name: cpp-verifier\ndescription: >\nmodel: x\n  note\n",
                   "name: cpp-verifier\nmodel: x\n  note\n", "name: other\ndescription: text\n",
                   "description: text\n")
        for header in headers:
            with self.subTest(header=header):
                self.write_agent(header)
                self.assertEqual(agent_context.findings(self.root), [INVALID_HEADER])

    def test_a_file_without_a_header_is_invalid(self):
        (self.root / AGENT).write_text("body\n", encoding="utf-8")
        self.assertEqual(agent_context.findings(self.root), [INVALID_HEADER])

    def test_each_denial_is_required(self):
        for denial in agent_context.DENIALS:
            with self.subTest(denial=denial):
                self.edit_settings(lambda settings: settings["permissions"]["deny"].remove(denial))
                self.assertEqual(agent_context.findings(self.root), [f"missing denial {denial}"])

    def test_a_matcher_that_selects_both_edit_tools_registers_the_hooks(self):
        for matcher in ("Write|Edit", "Edit|Write", "(Write|Edit)", "Write|Edit|Read", "*", "", None):
            with self.subTest(matcher=matcher):
                self.set_matchers(matcher)
                self.assertEqual(agent_context.findings(self.root), [])

    def test_a_matcher_that_misses_an_edit_tool_leaves_the_hooks_unregistered(self):
        for matcher in ("Read", "Write", "Edit", "NoSuch"):
            with self.subTest(matcher=matcher):
                self.set_matchers(matcher)
                self.assertEqual(agent_context.findings(self.root), [FORMAT_HOOK_MISSING, NOTES_HOOK_MISSING])

    def test_a_hook_needs_its_file(self):
        (self.root / FORMAT_HOOK).unlink()
        self.assertEqual(agent_context.findings(self.root), [FORMAT_HOOK_MISSING])

    def test_a_link_into_the_retired_tree_is_refused_in_any_case(self):
        for spelling in ("ue-src", "UE-SRC", "Ue-Src"):
            with self.subTest(spelling=spelling):
                target = self.root / spelling / "notes.md"
                target.parent.mkdir(exist_ok=True)
                target.write_text("x", encoding="utf-8")
                self.add_to_guide(f"\n[x](./{spelling}/notes.md)\n")
                self.assertEqual(agent_context.findings(self.root), [f"invalid local link {spelling}/notes.md"])
                self.restore(GUIDE)
                shutil.rmtree(self.root / spelling)

    def test_a_link_out_of_the_root_is_refused(self):
        self.add_to_guide("\n[x](./../outside.md)\n")
        self.assertEqual(agent_context.findings(self.root), ["invalid local link ../outside.md"])

    def test_each_vendored_skill_needs_its_link_and_its_file(self):
        for name in ("arc-lead", "low-entropy-design", "planning-session", "review-format", "spec-fidelity"):
            with self.subTest(name=name):
                path = f".claude/skills/{name}/SKILL.md"
                guide = self.root / GUIDE
                guide.write_text(guide.read_text(encoding="utf-8").replace(f"(./{path})", ""), encoding="utf-8")
                (self.root / path).unlink()
                self.assertEqual(agent_context.findings(self.root),
                                 [f"AGENTS.md missing link to {path}", f"missing {path}"])
                self.restore(GUIDE)
                self.restore(path)

    def test_the_delegate_rule_is_required_without_a_link_from_the_guide(self):
        (self.root / ".claude/rules/delegate-sop.md").unlink()
        self.assertEqual(agent_context.findings(self.root), ["missing .claude/rules/delegate-sop.md"])

    def test_findings_end_fail_and_are_printed(self):
        (self.root / ".claude/skills/cpp-style/SKILL.md").unlink()
        code, printed = self.run_check()
        self.assertEqual(code, Verdict.FAIL)
        self.assertIn("missing .claude/skills/cpp-style/SKILL.md", printed)

    def test_clean_guidance_ends_pass(self):
        self.assertEqual(self.run_check()[0], Verdict.PASS)

    def test_unreadable_guidance_ends_incomplete(self):
        damage = {"settings that are not JSON": lambda: (self.root / SETTINGS).write_text("{", encoding="utf-8"),
                  "no guide": (self.root / GUIDE).unlink,
                  "no hooks in the settings": lambda: self.edit_settings(lambda settings: settings.pop("hooks")),
                  "a matcher that is not a pattern": lambda: self.set_matchers("(")}
        for name, harm in damage.items():
            with self.subTest(damage=name):
                self.restore(GUIDE)
                self.restore(SETTINGS)
                harm()
                code, printed = self.run_check()
                self.assertEqual(code, Verdict.INCOMPLETE)
                self.assertIn("cannot read agent guidance", printed)


class ValidateChangesTest(unittest.TestCase):
    """validate-changes with git's three listings replaced, the checks it selects replaced, and lint's own run of
    clang replaced."""

    def setUp(self):
        self.listings = {"diff": (), "--cached": (), "ls-files": ()}
        self.git_calls = []
        self.tools = mock.Mock()
        self.mocks = {
            "agent_operation": mock.Mock(return_value=Verdict.PASS),
            "check_operation": mock.Mock(return_value=Verdict.PASS),
            "tooling_operation": mock.Mock(return_value=Verdict.PASS),
            "git": mock.Mock(side_effect=self.git),
            "stream": mock.Mock(return_value=0),
            "source_findings": mock.Mock(return_value=[]),
            "lint_paths": mock.Mock(return_value=dev.lint.Report([], [])),
            "report_findings": mock.Mock(side_effect=lambda report: Verdict.FAIL if report.findings else Verdict.PASS),
        }
        owners = {"agent_operation": dev, "check_operation": dev, "tooling_operation": dev, "git": programs,
                  "stream": programs, "source_findings": dev.gate_checks, "lint_paths": dev.lint,
                  "report_findings": dev.lint}
        for name, owner in owners.items():
            self.enterContext(mock.patch.object(owner, name, self.mocks[name]))

    def git(self, root, *arguments):
        self.git_calls.append((root, arguments))
        key = "--cached" if "--cached" in arguments else arguments[0]
        return "".join(f"{name}\0" for name in self.listings[key])

    def validate(self, unstaged=(), staged=(), untracked=()) -> Verdict:
        for each in self.mocks.values():
            each.reset_mock()
        self.git_calls.clear()
        self.listings = {"diff": unstaged, "--cached": staged, "ls-files": untracked}
        return dev.validate_operation(self.tools, [])

    def assert_no_lint_or_source_checks(self) -> None:
        self.mocks["check_operation"].assert_not_called()
        self.mocks["lint_paths"].assert_not_called()
        self.mocks["source_findings"].assert_not_called()

    def test_guidance_is_always_checked_and_an_unrelated_change_selects_nothing_else(self):
        self.assertEqual(self.validate(untracked=["README.txt"]), Verdict.PASS)
        self.mocks["agent_operation"].assert_called_once()
        self.assert_no_lint_or_source_checks()
        self.mocks["tooling_operation"].assert_not_called()
        self.mocks["stream"].assert_not_called()

    def test_the_index_the_worktree_and_new_files_are_all_listed_without_the_retired_tree(self):
        self.validate(unstaged=["Notes/a.md"], staged=["Scripts/b.py"], untracked=["Scripts/c.py"])
        self.assertEqual(len(self.git_calls), 3)
        self.assertTrue(all(root == REPOSITORY and ":(exclude,top)ue-src" in arguments
                            for root, arguments in self.git_calls))
        self.assertEqual([("--cached" in arguments) for _, arguments in self.git_calls], [False, True, False])
        self.mocks["stream"].assert_called_once()
        self.mocks["tooling_operation"].assert_called_once_with(self.tools, [])

    def test_changed_cpp_is_linted_by_absolute_path_beside_the_source_checks(self):
        self.assertEqual(self.validate(staged=[SOURCE, "solver/src/deleted.cpp"]), Verdict.PASS)
        self.mocks["lint_paths"].assert_called_once()
        self.assertEqual(self.mocks["lint_paths"].call_args.args[2], [str(REPOSITORY / SOURCE)])
        self.mocks["source_findings"].assert_called_once_with(REPOSITORY)
        self.mocks["check_operation"].assert_not_called()

    def test_a_finding_of_the_source_checks_after_a_lint_is_the_verdict(self):
        self.mocks["source_findings"].return_value = [lint_files.Finding(SOURCE, 1, "rule", "message")]
        self.assertEqual(self.validate(staged=[SOURCE]), Verdict.FAIL)

    def test_the_worst_verdict_of_the_selected_checks_is_the_result(self):
        self.mocks["agent_operation"].return_value = Verdict.INCOMPLETE
        self.assertEqual(self.validate(staged=[SOURCE]), Verdict.INCOMPLETE)

    def test_a_deleted_cpp_file_alone_runs_the_source_checks_and_no_lint(self):
        self.assertEqual(self.validate(unstaged=["solver/src/deleted.cpp"]), Verdict.PASS)
        self.mocks["lint_paths"].assert_not_called()
        self.mocks["source_findings"].assert_called_once_with(REPOSITORY)
        self.mocks["report_findings"].assert_called_once()
        self.mocks["check_operation"].assert_not_called()

    def test_a_deleted_cpp_file_with_a_finding_fails(self):
        self.mocks["source_findings"].return_value = [lint_files.Finding("solver/src/x.cpp", 1, "rule", "message")]
        self.assertEqual(self.validate(unstaged=["solver/src/deleted.cpp"]), Verdict.FAIL)

    def test_a_change_to_vendored_cpp_runs_the_source_checks_and_no_lint(self):
        vendored = f"{lint_files.VENDORED}include/gtest/gtest.h"
        self.assertEqual(self.validate(unstaged=[vendored]), Verdict.PASS)
        self.mocks["lint_paths"].assert_not_called()
        self.mocks["source_findings"].assert_called_once_with(REPOSITORY)

    def test_a_change_to_a_file_the_source_checks_read_runs_them_and_no_lint(self):
        for name in ("solver/CHANGELOG.md", "solver/CMakeLists.txt", "CMakeLists.txt", "LICENSE",
                     "tests/run_suite.cmake", "tests/third_party/googletest/LICENSE"):
            with self.subTest(name=name):
                self.assertEqual(self.validate(unstaged=[name]), Verdict.PASS)
                self.mocks["lint_paths"].assert_not_called()
                self.mocks["check_operation"].assert_not_called()
                self.mocks["source_findings"].assert_called_once_with(REPOSITORY)

    def test_a_change_to_a_lint_input_runs_the_whole_check(self):
        for name in lint_files.LINT_INPUTS:
            with self.subTest(name=name):
                self.assertEqual(self.validate(unstaged=[name]), Verdict.PASS)
                self.mocks["check_operation"].assert_called_once_with(self.tools, [])
                self.mocks["lint_paths"].assert_not_called()

    def test_a_file_staged_and_changed_again_is_refused_naming_it(self):
        with self.assertRaises(programs.Refusal) as refusal:
            self.validate(unstaged=["Scripts/a.py", "Notes/b.md"], staged=["Scripts/a.py", "Scripts/c.py"])
        self.assertIn("Scripts/a.py", str(refusal.exception))
        self.assertNotIn("Scripts/c.py", str(refusal.exception))
        self.mocks["agent_operation"].assert_not_called()

    def test_the_refusal_ends_the_operation_incomplete(self):
        self.listings = {"diff": ("Scripts/a.py",), "--cached": ("Scripts/a.py",), "ls-files": ()}
        printed = io.TextIOWrapper(io.BytesIO(), encoding="utf-8")
        with (mock.patch.object(dev.host_toolchain, "resolve"), contextlib.redirect_stdout(printed),
              contextlib.redirect_stderr(io.TextIOWrapper(io.BytesIO(), encoding="utf-8"))):
            code = dev.main(["validate-changes"])
        printed.flush()
        text = printed.buffer.getvalue().decode("utf-8")
        self.assertEqual(code, Verdict.INCOMPLETE.value)
        self.assertIn("Scripts/a.py", text)
        self.assertEqual(text.splitlines()[-1], "validate-changes: INCOMPLETE")


if __name__ == "__main__":
    unittest.main()
