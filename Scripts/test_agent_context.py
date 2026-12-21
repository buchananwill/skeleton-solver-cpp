"""Regression checks for agent guidance and change selection."""

import shutil
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import agent_context
import dev
from toolchains import REPOSITORY, Verdict


class GuidanceTest(unittest.TestCase):
    def test_missing_skill_and_unlinked_role(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            for name in ("AGENTS.md", "CLAUDE.md", "Notes/_index.md", "Notes/_schema.md"):
                (root / name).parent.mkdir(exist_ok=True)
                shutil.copyfile(REPOSITORY / name, root / name)
            for name in ("agents", "hooks", "skills"):
                shutil.copytree(REPOSITORY / ".claude" / name, root / ".claude" / name)
            shutil.copyfile(REPOSITORY / ".claude/settings.json", root / ".claude/settings.json")
            self.assertEqual(agent_context.findings(root), [])
            (root / ".claude/skills/cpp-style/SKILL.md").unlink()
            guide = root / "AGENTS.md"
            guide.write_text(guide.read_text(encoding="utf-8").replace("(./.claude/agents/cpp-verifier.md)", ""),
                             encoding="utf-8")
            self.assertEqual(agent_context.findings(root), ["AGENTS.md missing link to .claude/agents/cpp-verifier.md",
                                                           "missing .claude/skills/cpp-style/SKILL.md"])

    def test_changes_include_index_worktree_and_new_files(self):
        changes = ["Notes/deleted.md\0", "solver/src/arrival.h\0solver/src/deleted.cpp\0", "Scripts/new.py\0"]
        with mock.patch.object(dev.programs, "git", side_effect=changes) as git, \
                mock.patch.object(dev, "agent_operation", return_value=Verdict.PASS), \
                mock.patch.object(dev, "lint_operation", return_value=Verdict.FAIL) as lint, \
                mock.patch.object(dev.programs, "stream", return_value=0) as notes, \
                mock.patch.object(dev, "tooling_operation", return_value=Verdict.PASS) as tooling:
            tools = mock.Mock()
            self.assertEqual(dev.validate_operation(tools, []), Verdict.FAIL)
            self.assertIn("--cached", git.call_args_list[1].args)
            self.assertTrue(all(":(exclude,top)ue-src" in call.args for call in git.call_args_list))
            lint.assert_called_once_with(tools, ["solver/src/arrival.h"])
            notes.assert_called_once()
            tooling.assert_called_once_with(tools, [])
