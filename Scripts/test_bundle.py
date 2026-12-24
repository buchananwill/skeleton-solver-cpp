"""Tests for `bundle`, on a scratch repository. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import contextlib
import io
import unittest
from pathlib import Path

import bundle
import programs
from programs import Refusal
from test_support import ScratchDirectory, commit_all

BRANCH = "feature/work"


class BundleTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        self.repository = self.root / "repository"
        self.repository.mkdir()
        programs.git(self.repository, "init", "-q", "-b", BRANCH)
        self.commit("one")
        self.base = self.head()

    def head(self) -> str:
        return programs.git(self.repository, "rev-parse", "HEAD").strip()

    def commit(self, text: str) -> None:
        (self.repository / "file.txt").write_text(text, encoding="utf-8")
        commit_all(self.repository)

    def fetched(self, commit: str | None = None) -> None:
        """`origin/<branch>` as the last fetch left it."""
        programs.git(self.repository, "update-ref", f"refs/remotes/origin/{BRANCH}", commit or self.base)

    def references(self) -> str:
        return programs.git(self.repository, "show-ref")

    def test_a_new_commit_is_bundled_at_the_named_path_and_verifies(self):
        self.fetched()
        self.commit("two")
        path, branch = bundle.write_bundle(self.repository)
        short = programs.git(self.repository, "rev-parse", "--short", "HEAD").strip()
        self.assertEqual(path, self.repository / "build" / "bundles" / f"feature-work-{short}.bundle")
        self.assertEqual(branch, BRANCH)
        self.assertTrue(path.is_file())
        programs.git(self.repository, "bundle", "verify", str(path))

    def test_the_bundle_carries_the_new_commits_into_a_clone_at_the_base(self):
        self.fetched()
        self.commit("two")
        self.commit("three")
        path, _ = bundle.write_bundle(self.repository)
        clone = self.root / "clone"
        clone.mkdir()
        programs.git(clone, "init", "-q", "-b", "other")
        programs.git(clone, "fetch", "-q", str(self.repository), BRANCH)
        programs.git(clone, "update-ref", f"refs/heads/{BRANCH}", self.base)
        programs.git(clone, "fetch", "-q", str(path), f"{BRANCH}:refs/remotes/bundle/{BRANCH}")
        self.assertEqual(programs.git(clone, "rev-parse", f"refs/remotes/bundle/{BRANCH}").strip(), self.head())

    def test_it_changes_no_reference(self):
        self.fetched()
        self.commit("two")
        before = self.references()
        bundle.write_bundle(self.repository)
        self.assertEqual(self.references(), before)

    def test_it_prints_the_path_and_the_fetch_line(self):
        self.fetched()
        self.commit("two")
        printed = io.StringIO()
        with contextlib.redirect_stdout(printed):
            bundle.run(self.repository)
        lines = printed.getvalue().splitlines()
        path = Path(lines[0].removeprefix("bundle: "))
        self.assertTrue(path.is_file())
        self.assertEqual(lines[1], f"on Windows: git fetch <the folder it was downloaded to>/{path.name} "
                                   f"{BRANCH}:refs/remotes/bundle/{BRANCH}")
        self.assertEqual(lines[2], f"then: git merge --ff-only refs/remotes/bundle/{BRANCH}")

    def test_a_repository_with_nothing_fetched_from_origin_is_refused_by_name(self):
        with self.assertRaisesRegex(Refusal, f"{BRANCH} has no origin/{BRANCH} and nothing was fetched"):
            bundle.write_bundle(self.repository)
        self.assertFalse((self.repository / bundle.DIRECTORY).exists())

    def test_a_branch_made_here_carries_what_everything_fetched_from_origin_lacks(self):
        programs.git(self.repository, "update-ref", "refs/remotes/origin/main", self.base)
        self.commit("two")
        path, _ = bundle.write_bundle(self.repository)
        listed = programs.git(self.repository, "bundle", "verify", str(path))
        self.assertIn(self.base, listed)
        clone = self.root / "clone"
        clone.mkdir()
        programs.git(clone, "init", "-q", "-b", "other")
        programs.git(clone, "fetch", "-q", str(self.repository), f"{self.base}:refs/heads/main")
        programs.git(clone, "fetch", "-q", str(path), f"{BRANCH}:refs/remotes/bundle/{BRANCH}")
        self.assertEqual(programs.git(clone, "rev-parse", f"refs/remotes/bundle/{BRANCH}").strip(), self.head())

    def test_a_branch_made_here_with_nothing_new_is_refused_by_name(self):
        programs.git(self.repository, "update-ref", "refs/remotes/origin/main", self.head())
        with self.assertRaisesRegex(Refusal, f"{BRANCH} has no commit that origin lacks"):
            bundle.write_bundle(self.repository)

    def test_a_branch_with_no_new_commit_is_refused_by_name(self):
        self.fetched(self.head())
        with self.assertRaisesRegex(Refusal, f"{BRANCH} has no commit that origin/{BRANCH} lacks"):
            bundle.write_bundle(self.repository)

    def test_a_detached_head_is_refused_by_name(self):
        programs.git(self.repository, "checkout", "-q", "--detach")
        with self.assertRaisesRegex(Refusal, "HEAD is detached"):
            bundle.write_bundle(self.repository)


if __name__ == "__main__":
    unittest.main()
