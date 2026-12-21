"""Check project guidance without requiring Git, a compiler or a particular agent client."""

import json
import re
from pathlib import Path

USER_SKILLS = ("arc-lead", "low-entropy-design", "planning-session", "review-format", "spec-fidelity")
SKILLS = ("cpp-style", "cpp-safety", "cpp-testing", "journal", "notes-protocol", "standing-cpp-team")
ROLES = ("cpp-implementer", "cpp-safety-correctness-reviewer", "cpp-style-decomposition-reviewer", "cpp-verifier")


def findings(root: Path) -> list[str]:
    guide = (root / "AGENTS.md").read_text(encoding="utf-8")
    links = set(re.findall(r"\]\(\./([^#)]+)", guide))
    required = {"CLAUDE.md", *(f".claude/skills/{name}/SKILL.md" for name in SKILLS),
                *(f".claude/agents/{name}.md" for name in ROLES)}
    errors = [f"AGENTS.md missing link to {path}" for path in sorted(required - links)]
    for path in sorted(links | required):
        file = root / path
        if ".." in Path(path).parts or "ue-src" in Path(path).parts or not file.resolve().is_relative_to(root):
            errors.append(f"invalid local link {path}")
        elif not file.exists():
            errors.append(f"missing {path}")
        elif path in required and path.startswith(".claude/"):
            name = file.parent.name if file.name == "SKILL.md" else file.stem
            header = file.read_text(encoding="utf-8").split("---", 2)
            if len(header) != 3 or f"name: {name}" not in header[1].splitlines() or "description:" not in header[1]:
                errors.append(f"invalid name or description in {path}")
    settings = json.loads((root / ".claude/settings.json").read_text(encoding="utf-8"))
    commands = [hook["command"] for group in settings["hooks"]["PostToolUse"] for hook in group["hooks"]]
    for hook in ("format-cpp.py", "check-notes-schema.py"):
        path = f".claude/hooks/{hook}"
        if not (root / path).is_file() or not any(path in command for command in commands):
            errors.append(f"missing hook or registration for {path}")
    if "Skill(ue-reference)" not in settings["permissions"]["deny"]:
        errors.append("missing ue-reference denial")
    return errors


def check(root: Path, home: Path) -> int:
    try:
        errors = findings(root)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"cannot read agent guidance: {error}")
        return 1
    for error in errors:
        print(error)
    for name in USER_SKILLS:
        path = home / ".claude" / "skills" / name / "SKILL.md"
        print(f"{name}: {path if path.is_file() else 'unavailable for roles requiring this skill'}")
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(check(Path(__file__).resolve().parents[1], Path.home()))
