"""`python Scripts/dev.py bundle`: the current branch's commits that `origin` lacks, in one file (Linux workspace decision
27, SSC.D522).

A host that cannot reach `github.com` takes the last fetched `origin/<branch>` as the base, or for a branch made here,
everything last fetched from `origin`. It changes no ref.
"""

from __future__ import annotations

from pathlib import Path

import programs
from programs import Refusal

DIRECTORY = Path("build") / "bundles"


def current_branch(root: Path) -> str:
    try:
        return programs.git(root, "symbolic-ref", "--short", "HEAD").strip()
    except Refusal as refusal:
        raise Refusal("bundle needs a current branch, and HEAD is detached") from refusal


def has_reference(root: Path, reference: str) -> bool:
    try:
        programs.git(root, "rev-parse", "--verify", "--quiet", reference)
    except Refusal:
        return False
    return True


def base_of(root: Path, branch: str) -> tuple[str, list[str]]:
    """What the bundle stops at, as a refusal names it and as git takes it: the branch's last fetched state on `origin`,
    or where a branch was made here and has none, all that was last fetched from `origin`."""
    base = f"origin/{branch}"
    if has_reference(root, f"refs/remotes/{base}"):
        return base, [f"^{base}"]
    if not programs.git(root, "for-each-ref", "--count=1", "refs/remotes/origin/").strip():
        raise Refusal(f"{branch} has no {base} and nothing was fetched from origin: nothing says what origin lacks")
    return "origin", ["--not", "--remotes=origin"]


def write_bundle(root: Path) -> tuple[Path, str]:
    """The verified bundle and the branch it carries."""
    branch = current_branch(root)
    named, excluded = base_of(root, branch)
    if int(programs.git(root, "rev-list", "--count", "HEAD", *excluded).strip()) == 0:
        raise Refusal(f"{branch} has no commit that {named} lacks")
    short = programs.git(root, "rev-parse", "--short", "HEAD").strip()
    path = root / DIRECTORY / f"{branch.replace('/', '-')}-{short}.bundle"
    path.parent.mkdir(parents=True, exist_ok=True)
    programs.git(root, "bundle", "create", "--quiet", str(path), branch, *excluded)
    programs.git(root, "bundle", "verify", "--quiet", str(path))
    return path, branch


def run(root: Path) -> None:
    path, branch = write_bundle(root)
    brought = f"refs/remotes/bundle/{branch}"  # fetching into the branch itself is refused where it is checked out
    print(f"bundle: {path}")
    print(f"on Windows: git fetch <the folder it was downloaded to>/{path.name} {branch}:{brought}")
    print(f"then: git merge --ff-only {brought}")
