"""Check project guidance without requiring Git, a compiler or a particular agent client."""

import json
import re
from pathlib import Path
from typing import Any

from programs import CLOSED_TREE
from toolchains import Verdict

USER_SKILLS = ("arc-lead", "low-entropy-design", "planning-session", "review-format", "spec-fidelity")
SKILLS = ("cpp-style", "cpp-safety", "cpp-testing", "journal", "notes-protocol", "standing-cpp-team")
ROLES = ("cpp-implementer", "cpp-safety-correctness-reviewer", "cpp-style-decomposition-reviewer", "cpp-verifier")
DENIALS = ("Read(//d/Coding/UnrealEngine/**)", "Read(//**/Epic Games/UE_*/**)", "Agent(ue-source-explorer)",
           "Skill(ue-reference)")
HOOKS = ("format-cpp.py", "check-notes-schema.py")
EDIT_TOOLS = ("Write", "Edit")
EVERY_TOOL_MATCHERS = ("", "*")  # what Claude Code reads as every tool
BLOCK_SCALAR = re.compile(r"[>|]([1-9][+-]?|[+-][1-9]?)?")  # a block scalar's indicator, whose text is on later lines


def block_has_text(following: list[str]) -> bool:
    """Whether the block that opens the lines, its indented and blank lines up to the next key, holds any text."""
    block = []
    for line in following:
        if line.strip() and not line.startswith((" ", "\t")):
            break
        block.append(line.strip())
    return any(block)


def has_description(header: list[str]) -> bool:
    """Whether the header has a `description:` key with text, on its line or in its own indented block."""
    for number, line in enumerate(header):
        if line.startswith("description:"):
            value = line.removeprefix("description:").strip()
            if not value or value.startswith("#") or BLOCK_SCALAR.fullmatch(value):
                return block_has_text(header[number + 1:])
            return value.strip("\"' ") != ""
    return False


def header_is_valid(file: Path, name: str) -> bool:
    """Whether the front matter names the file's agent or skill and describes it."""
    parts = file.read_text(encoding="utf-8").split("---", 2)
    lines = parts[1].splitlines() if len(parts) == 3 else []
    return f"name: {name}" in lines and has_description(lines)


def is_invalid_link(root: Path, path: str) -> bool:
    """Whether the link leaves the root or leads into the closed tree, however it is spelt on a file system that
    ignores case."""
    parts = Path(path).parts
    resolved = (root / path).resolve()
    return (".." in parts or not resolved.is_relative_to(root)
            or CLOSED_TREE in {part.lower() for part in (*parts, *resolved.relative_to(root).parts)})


def selects_edit_tools(matcher: str) -> bool:
    return matcher in EVERY_TOOL_MATCHERS or all(re.fullmatch(matcher, tool) for tool in EDIT_TOOLS)


def hook_is_registered(settings: dict[str, Any], path: str) -> bool:
    """Whether a PostToolUse group whose matcher selects every edit tool runs the hook."""
    return any(path in hook["command"]
               for group in settings["hooks"]["PostToolUse"] if selects_edit_tools(group.get("matcher", ""))
               for hook in group["hooks"])


def findings(root: Path) -> list[str]:
    guide = (root / "AGENTS.md").read_text(encoding="utf-8")
    links = set(re.findall(r"\]\(\./([^#)]+)", guide))
    required = {"CLAUDE.md", *(f".claude/skills/{name}/SKILL.md" for name in SKILLS),
                *(f".claude/agents/{name}.md" for name in ROLES)}
    errors = [f"AGENTS.md missing link to {path}" for path in sorted(required - links)]
    for path in sorted(links | required):
        file = root / path
        if is_invalid_link(root, path):
            errors.append(f"invalid local link {path}")
        elif not file.exists():
            errors.append(f"missing {path}")
        elif path in required and path.startswith(".claude/"):
            name = file.parent.name if file.name == "SKILL.md" else file.stem
            if not header_is_valid(file, name):
                errors.append(f"invalid name or description in {path}")
    settings = json.loads((root / ".claude/settings.json").read_text(encoding="utf-8"))
    for hook in HOOKS:
        path = f".claude/hooks/{hook}"
        if not (root / path).is_file() or not hook_is_registered(settings, path):
            errors.append(f"missing hook or registration for {path}")
    errors += [f"missing denial {denial}" for denial in DENIALS if denial not in settings["permissions"]["deny"]]
    return errors


def check(root: Path, home: Path) -> Verdict:
    try:
        errors = findings(root)
    except (OSError, ValueError, KeyError, TypeError, re.error) as error:
        print(f"cannot read agent guidance: {error}")
        return Verdict.INCOMPLETE
    for error in errors:
        print(error)
    for name in USER_SKILLS:
        path = home / ".claude" / "skills" / name / "SKILL.md"
        print(f"{name}: {path if path.is_file() else 'unavailable for roles requiring this skill'}")
    return Verdict.FAIL if errors else Verdict.PASS


if __name__ == "__main__":
    raise SystemExit(check(Path(__file__).resolve().parents[1], Path.home()).value)
