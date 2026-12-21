"""Check project guidance without requiring Git, a compiler or a particular agent client."""

import json
import re
from pathlib import Path
from typing import Any

from toolchains import Verdict

USER_SKILLS = ("arc-lead", "low-entropy-design", "planning-session", "review-format", "spec-fidelity")
SKILLS = ("cpp-style", "cpp-safety", "cpp-testing", "journal", "notes-protocol", "standing-cpp-team")
ROLES = ("cpp-implementer", "cpp-safety-correctness-reviewer", "cpp-style-decomposition-reviewer", "cpp-verifier")
DENIALS = ("Read(//d/Coding/UnrealEngine/**)", "Read(//**/Epic Games/UE_*/**)", "Agent(ue-source-explorer)",
           "Skill(ue-reference)")
HOOKS = ("format-cpp.py", "check-notes-schema.py")
EDIT_TOOLS = ("Write", "Edit")
CLOSED_TREE = "ue-src"
BLOCK_SCALARS = (">", "|", ">-", "|-", ">+", "|+")


def has_description(header: list[str]) -> bool:
    """Whether the header has a `description:` key with text, on its line or in the indented block after it."""
    for number, line in enumerate(header):
        if line.startswith("description:"):
            value = line.removeprefix("description:").strip()
            if value and value not in BLOCK_SCALARS:
                return True
            return any(text.startswith((" ", "\t")) and text.strip() for text in header[number + 1:])
    return False


def is_closed(root: Path, path: str) -> bool:
    """Whether the link leads into the retired tree, however it is spelt on a file system that ignores case."""
    resolved = (root / path).resolve()
    beneath_root = resolved.relative_to(root).parts if resolved.is_relative_to(root) else resolved.parts
    return CLOSED_TREE in {part.lower() for part in (*Path(path).parts, *beneath_root)}


def hook_is_registered(settings: dict[str, Any], path: str) -> bool:
    """Whether a PostToolUse group whose matcher selects every edit tool runs the hook."""
    return any(path in hook["command"] and all(re.fullmatch(group["matcher"], tool) for tool in EDIT_TOOLS)
               for group in settings["hooks"]["PostToolUse"] for hook in group["hooks"])


def findings(root: Path) -> list[str]:
    guide = (root / "AGENTS.md").read_text(encoding="utf-8")
    links = set(re.findall(r"\]\(\./([^#)]+)", guide))
    required = {"CLAUDE.md", *(f".claude/skills/{name}/SKILL.md" for name in SKILLS),
                *(f".claude/agents/{name}.md" for name in ROLES)}
    errors = [f"AGENTS.md missing link to {path}" for path in sorted(required - links)]
    for path in sorted(links | required):
        file = root / path
        if ".." in Path(path).parts or is_closed(root, path) or not file.resolve().is_relative_to(root):
            errors.append(f"invalid local link {path}")
        elif not file.exists():
            errors.append(f"missing {path}")
        elif path in required and path.startswith(".claude/"):
            name = file.parent.name if file.name == "SKILL.md" else file.stem
            header = file.read_text(encoding="utf-8").split("---", 2)
            lines = header[1].splitlines() if len(header) == 3 else []
            if f"name: {name}" not in lines or not has_description(lines):
                errors.append(f"invalid name or description in {path}")
    settings = json.loads((root / ".claude/settings.json").read_text(encoding="utf-8"))
    for hook in HOOKS:
        path = f".claude/hooks/{hook}"
        if not (root / path).is_file() or not hook_is_registered(settings, path):
            errors.append(f"missing hook or registration for {path}")
    errors += [f"missing denial {denial}" for denial in DENIALS if denial not in settings["permissions"]["deny"]]
    return errors


def check(root: Path, home: Path) -> int:
    try:
        errors = findings(root)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"cannot read agent guidance: {error}")
        return Verdict.INCOMPLETE.value
    for error in errors:
        print(error)
    for name in USER_SKILLS:
        path = home / ".claude" / "skills" / name / "SKILL.md"
        print(f"{name}: {path if path.is_file() else 'unavailable for roles requiring this skill'}")
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(check(Path(__file__).resolve().parents[1], Path.home()))
