"""Print what a delegate needs to take up a role, with a receipt of the text (SSC.D518).

    role.py <role>            the role's definition, the whole of each skill it needs, and a receipt line
    role.py receipt <role>    the receipt alone

The agent and skill files are the one source of the text. The receipt is a short hash over exactly the text printed
before its line, so any change to one of those files makes an older receipt stale. It shows that the text was printed,
not that it was applied.
"""

from __future__ import annotations

import hashlib
import sys
from pathlib import Path

REPOSITORY = Path(__file__).resolve().parents[1]
RECEIPT_LENGTH = 12

# What each `.claude/agents/<role>.md` says it loads.
ROLE_SKILLS = {
    "cpp-implementer": ("cpp-style", "cpp-safety", "cpp-testing", "low-entropy-design", "spec-fidelity"),
    "cpp-safety-correctness-reviewer": ("cpp-safety", "spec-fidelity", "cpp-testing", "cpp-style", "review-format"),
    "cpp-style-decomposition-reviewer": ("cpp-style", "low-entropy-design", "review-format"),
    "cpp-verifier": (),
}


class RoleError(Exception):
    pass


def role_files(role: str) -> list[str]:
    """The files a role is made of, relative to the repository root: its definition, then its skills."""
    if role not in ROLE_SKILLS:
        raise RoleError(f"unknown role '{role}'; the roles are: {', '.join(ROLE_SKILLS)}")
    return [f".claude/agents/{role}.md", *(f".claude/skills/{skill}/SKILL.md" for skill in ROLE_SKILLS[role])]


def role_text(root: Path, role: str) -> str:
    """Line endings are read as LF, so a checkout's line endings do not change the receipt."""
    sections = []
    for name in role_files(role):
        path = root / name
        if not path.is_file():
            raise RoleError(f"role '{role}' needs {name}, which does not exist")
        sections.append(f"===== {name} =====\n{path.read_text(encoding='utf-8')}\n")
    return "".join(sections)


def receipt_of(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()[:RECEIPT_LENGTH]


def receipt(root: Path, role: str) -> str:
    return receipt_of(role_text(root, role))


def main(argv: list[str] | None = None) -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", newline="\n")
    try:
        match sys.argv[1:] if argv is None else argv:
            case ["receipt", role]:
                print(receipt(REPOSITORY, role))
            case [role]:
                text = role_text(REPOSITORY, role)
                print(f"{text}Receipt: {receipt_of(text)}")
            case _:
                raise RoleError(f"usage: role.py [receipt] <role>; the roles are: {', '.join(ROLE_SKILLS)}")
    except RoleError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
