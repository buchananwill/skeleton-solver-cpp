"""Tests of the tree's reading on real repositories, where Git's own configuration can hide a change. `python
Scripts/dev.py tooling` runs them.
"""

from __future__ import annotations

import gate
import programs
import test_support
import tree_state

TRACKED = "solver/a.cpp"


class ReadTreeTest(test_support.ScratchDirectory):
    def setUp(self):
        super().setUp()
        self.write(TRACKED, "int a;\n")
        programs.git(self.root, "init", "-q")
        test_support.commit_all(self.root)

    def changes(self) -> tuple[str, ...]:
        return tree_state.read_tree(self.root).changes

    def test_a_clean_tree_has_no_changes_and_names_its_commit(self):
        state = tree_state.read_tree(self.root)
        self.assertEqual(state.changes, ())
        self.assertEqual(state.commit, programs.git(self.root, "rev-parse", "HEAD").strip())

    def test_an_edit_is_a_change(self):
        self.write(TRACKED, "int b;\n")
        self.assertEqual(self.changes(), (f" M {TRACKED}",))

    def test_a_new_file_is_a_change_though_git_is_told_not_to_show_untracked_files(self):
        programs.git(self.root, "config", "status.showUntrackedFiles", "no")
        self.write("solver/new/b.cpp", "int b;\n")
        self.assertEqual(self.changes(), ("?? solver/new/b.cpp",))

    def test_a_file_git_is_told_not_to_compare_is_a_change_whatever_it_holds(self):
        for flag, tag in (("--skip-worktree", "S"), ("--assume-unchanged", "h")):
            with self.subTest(flag=flag):
                programs.git(self.root, "update-index", flag, TRACKED)
                self.write(TRACKED, "int b;\n")
                self.assertEqual(self.changes(), (f"{tag}  {TRACKED}",))
                programs.git(self.root, "update-index", flag.replace("--", "--no-"), TRACKED)
                self.write(TRACKED, "int a;\n")

    def test_what_keeps_leaves_out_is_no_change_and_the_reading_carries_it(self):
        self.write("README.md", "a\n")
        programs.git(self.root, "update-index", "--skip-worktree", TRACKED)

        def keeps(name: str) -> bool:
            return name == "other"

        state = tree_state.read_tree(self.root, keeps)
        self.assertEqual(state.changes, ())
        self.assertIs(state.keeps, keeps)

    def test_the_gate_s_reading_counts_an_uncompared_file_it_judges_and_only_that(self):
        self.write("README.md", "a\n")
        test_support.commit_all(self.root)
        for flag, tag in (("--skip-worktree", "S"), ("--assume-unchanged", "h")):
            with self.subTest(flag=flag):
                programs.git(self.root, "update-index", flag, TRACKED, "README.md")
                self.assertEqual(tree_state.read_tree(self.root, gate.is_judged).changes, (f"{tag}  {TRACKED}",))
                programs.git(self.root, "update-index", flag.replace("--", "--no-"), TRACKED, "README.md")
