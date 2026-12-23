"""`python Scripts/dev.py bundle`: the current branch's commits that `origin` lacks, in one file (Linux workspace decision
27, SSC.D522).

A host that cannot reach `github.com` takes the last fetched `origin/<branch>` as the base. It changes no ref.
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


def require_base(root: Path, branch: str) -> str:
    """The base of the bundle: the branch's last fetched state on `origin`."""
    base = f"origin/{branch}"
    try:
        programs.git(root, "rev-parse", "--verify", "--quiet", f"refs/remotes/{base}")
    except Refusal as refusal:
        raise Refusal(f"{branch} has no {base} to take as the base: nothing says what origin lacks") from refusal
    return base


def write_bundle(root: Path) -> tuple[Path, str]:
    """The verified bundle and the branch it carries."""
    branch = current_branch(root)
    base = require_base(root, branch)
    if int(programs.git(root, "rev-list", "--count", f"{base}..HEAD").strip()) == 0:
        raise Refusal(f"{branch} has no commit that {base} lacks")
    short = programs.git(root, "rev-parse", "--short", "HEAD").strip()
    path = root / DIRECTORY / f"{branch.replace('/', '-')}-{short}.bundle"
    path.parent.mkdir(parents=True, exist_ok=True)
    programs.git(root, "bundle", "create", "--quiet", str(path), branch, f"^{base}")
    programs.git(root, "bundle", "verify", "--quiet", str(path))
    return path, branch


def run(root: Path) -> None:
    path, branch = write_bundle(root)
    print(f"bundle: {path}")
    print(f"on Windows: git fetch {path.name} {branch}:{branch}")
