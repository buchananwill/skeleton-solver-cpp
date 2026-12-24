"""Whether a run stands on one clean commit: the tree at each of its ends, and the judgement of the two (foundation
decision 27, verification decision 9).
"""

from __future__ import annotations

from collections.abc import Callable
from pathlib import Path
from typing import NamedTuple

import programs
from verdicts import Verdict

Keeps = Callable[[str], bool]  # whether a change to the path counts


class TreeState(NamedTuple):
    commit: str
    changes: tuple[str, ...]  # in the form of `git status --porcelain`'s lines
    keeps: Keeps | None  # what the reading counted, which the reading it is judged with counts too


def status_paths(line: str) -> list[str]:
    """The paths a line of `git status --porcelain` names, a rename's both."""
    return [name.strip('"') for name in line[3:].split(" -> ")]


def uncompared_lines(root: Path) -> list[str]:
    """The tracked files Git is told not to compare, so that status cannot show their edits: `git ls-files -v` tags a
    skip-worktree file `S` and an assume-unchanged one in lower case."""
    return [f"{line[0]}  {line[2:]}" for line in programs.git(root, "ls-files", "-v").splitlines()
            if line[0] == "S" or line[0].islower()]


def read_tree(root: Path, keeps: Keeps | None = None) -> TreeState:
    """The commit and what differs from it, each untracked file by name whatever Git's configuration says; with `keeps`,
    only of the paths it keeps."""
    commit = programs.git(root, "rev-parse", "HEAD").strip()
    status = programs.git(root, "status", "--porcelain", "--untracked-files=all").splitlines()
    changes = [line for line in (*status, *uncompared_lines(root))
               if keeps is None or any(map(keeps, status_paths(line)))]
    return TreeState(commit, tuple(changes), keeps)


def report_tree(root: Path, keeps: Keeps | None = None) -> TreeState:
    state = read_tree(root, keeps)
    print(f"commit: {state.commit}")
    print("tree: not clean" if state.changes else "tree: clean")
    for change in state.changes:
        print(f"  {change}")
    return state


def judge_tree(root: Path, opening: TreeState) -> Verdict:
    """PASS only where a run opened on a clean tree and closes on it at the same commit, so that what it passed is that
    commit. No check failed otherwise, so the run is INCOMPLETE, and its last lines say why. It reads the two ends and
    nothing between them, so an edit undone before the closing read goes unseen."""
    closing = report_tree(root, opening.keeps)
    if opening.changes or closing.changes or opening.commit != closing.commit:
        print(f"tree: this run opened at {opening.commit} with {len(opening.changes)} changes, so it stands on no one "
              "clean commit")
        return Verdict.INCOMPLETE
    return Verdict.PASS
