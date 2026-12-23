#!/usr/bin/env python3
"""Split an approved planning-session plan into per-phase files plus an index.

Reads a single plan markdown file that uses `<!-- PHASE-BOUNDARY -->` markers
immediately before each phase. Creates a sibling directory named after the plan,
containing _index.md (preserved frontmatter + shared preamble + numbered links)
and one phase-N-<slug>.md per phase (preserved frontmatter + promoted H1 +
backlink + phase body). Relative markdown links are rewritten to add one extra
`../` so they resolve from the deeper directory.

Usage:
    python split_plan.py <plan.md> [--keep]

Options:
    --keep   Preserve the original plan file (default: delete it after split).
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

PHASE_BOUNDARY = "<!-- PHASE-BOUNDARY -->"

FRONTMATTER_RE = re.compile(r"\A---\r?\n(.*?)\r?\n---\r?\n", re.DOTALL)
PHASE_HEADER_RE = re.compile(r"^##\s+Phase\s+(\d+)\s*[:—–-]\s*(.+?)\s*$", re.MULTILINE)
H1_RE = re.compile(r"^#\s+(.+?)\s*$", re.MULTILINE)
TITLE_FIELD_RE = re.compile(r"^title:\s*.*$", re.MULTILINE)
LINK_RE = re.compile(r"(!?\[[^\]]*\])\(([^)\s]+)((?:\s+\"[^\"]*\")?)\)")


def slugify(text: str) -> str:
    text = text.lower().strip()
    text = re.sub(r"[`'\"\u2018\u2019\u201c\u201d]", "", text)
    text = re.sub(r"[^a-z0-9]+", "-", text)
    return text.strip("-") or "phase"


def adjust_link_target(target: str) -> str:
    if not target:
        return target
    if target.startswith(("http://", "https://", "mailto:", "tel:", "data:", "#", "/")):
        return target
    if target.startswith("./"):
        return "../" + target[2:]
    return "../" + target


def adjust_relative_links(body: str) -> str:
    def repl(m: re.Match) -> str:
        return f"{m.group(1)}({adjust_link_target(m.group(2))}{m.group(3)})"

    return LINK_RE.sub(repl, body)


def split_frontmatter(content: str) -> tuple[str | None, str]:
    m = FRONTMATTER_RE.match(content)
    if not m:
        return None, content
    return m.group(1), content[m.end():]


def replace_title_field(frontmatter: str, new_title: str) -> str:
    quoted = f'title: "{new_title}"'
    if TITLE_FIELD_RE.search(frontmatter):
        return TITLE_FIELD_RE.sub(quoted, frontmatter, count=1)
    sep = "" if frontmatter.endswith("\n") or not frontmatter else "\n"
    return f"{frontmatter}{sep}{quoted}"


def emit(frontmatter: str | None, body: str) -> str:
    body = body.rstrip() + "\n"
    if frontmatter is None:
        return body
    return f"---\n{frontmatter}\n---\n\n{body}"


def promote_phase_header(chunk: str) -> str:
    return re.sub(
        r"^##\s+(Phase\s+\d+\s*[:—–-]\s*.+?)\s*$",
        r"# \1",
        chunk,
        count=1,
        flags=re.MULTILINE,
    )


def inject_backlink(body: str, backlink: str) -> str:
    """Insert the backlink as its own paragraph immediately after the H1 line.

    The backlink is inserted *after* relative-link adjustment so its `./_index.md`
    target is not itself rewritten — phase files are siblings of `_index.md` in
    the new directory.
    """
    lines = body.split("\n")
    out: list[str] = []
    injected = False
    for line in lines:
        out.append(line)
        if not injected and re.match(r"^#\s+Phase\s+\d+", line):
            out.append("")
            out.append(backlink)
            out.append("")
            injected = True
    return "\n".join(out)


def find_repo_root(start: Path) -> Path | None:
    """Walk upward from `start` to locate a `.git` entry. Returns the directory
    containing it, or None if no repo root is found before hitting the filesystem
    root. `.git` may be a directory (normal repo) or a file (worktree)."""
    current = start.resolve()
    if current.is_file():
        current = current.parent
    while True:
        if (current / ".git").exists():
            return current
        if current.parent == current:
            return None
        current = current.parent


def list_repo_md_files(repo_root: Path) -> list[Path]:
    """Enumerate `.md` files in the repo, respecting .gitignore when git is
    available. Falls back to a plain rglob (skipping .git) when git is absent
    or fails."""
    try:
        result = subprocess.run(
            ["git", "-C", str(repo_root), "ls-files", "-co", "--exclude-standard", "*.md"],
            capture_output=True,
            text=True,
            check=True,
        )
        files = [repo_root / line for line in result.stdout.splitlines() if line]
        if files:
            return files
    except (FileNotFoundError, subprocess.CalledProcessError):
        pass
    return [p for p in repo_root.rglob("*.md") if ".git" not in p.parts]


def rewrite_links_to_plan(
    content: str,
    containing_dir: Path,
    original_resolved: Path,
    new_index_resolved: Path,
) -> str:
    """Rewrite any markdown link in `content` whose target resolves to
    `original_resolved` so that it points at `new_index_resolved` (with the
    relative path recomputed from `containing_dir`). Anchors and titles are
    preserved."""

    def repl(m: re.Match) -> str:
        prefix = m.group(1)
        target = m.group(2)
        title = m.group(3) or ""
        if target.startswith(("http://", "https://", "mailto:", "tel:", "data:", "#", "/")):
            return m.group(0)
        path_part, sep, fragment = target.partition("#")
        if not path_part:
            return m.group(0)
        try:
            resolved = (containing_dir / path_part).resolve()
        except (OSError, ValueError):
            return m.group(0)
        if resolved != original_resolved:
            return m.group(0)
        new_rel = os.path.relpath(new_index_resolved, containing_dir).replace(os.sep, "/")
        if not new_rel.startswith((".", "/")):
            new_rel = "./" + new_rel
        new_target = new_rel + (sep + fragment if sep else "")
        return f"{prefix}({new_target}{title})"

    return LINK_RE.sub(repl, content)


def update_inbound_references(
    repo_root: Path,
    original_plan_path: Path,
    new_index_path: Path,
    new_dir: Path,
) -> tuple[int, list[Path]]:
    """Scan every markdown file in `repo_root` for links pointing at
    `original_plan_path` and rewrite them to `new_index_path`. Skips files
    inside `new_dir` (the freshly-created split output). Returns
    (files_updated_count, list_of_updated_paths)."""
    original_resolved = original_plan_path.resolve()
    new_index_resolved = new_index_path.resolve()
    new_dir_resolved = new_dir.resolve()
    updated: list[Path] = []
    for md_path in list_repo_md_files(repo_root):
        try:
            md_path.resolve().relative_to(new_dir_resolved)
            continue
        except ValueError:
            pass
        if not md_path.is_file():
            continue
        try:
            content = md_path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            continue
        new_content = rewrite_links_to_plan(
            content, md_path.parent, original_resolved, new_index_resolved
        )
        if new_content != content:
            md_path.write_text(new_content, encoding="utf-8")
            updated.append(md_path)
    return len(updated), updated


def split_plan(plan_path: Path, keep_original: bool) -> None:
    raw = plan_path.read_text(encoding="utf-8")
    frontmatter, body = split_frontmatter(raw)

    parts = body.split(PHASE_BOUNDARY)
    if len(parts) < 2:
        sys.exit(
            f"No `{PHASE_BOUNDARY}` markers found in {plan_path}. "
            "The plan must use one before each phase."
        )

    preamble = parts[0].strip("\n")
    phase_chunks = [chunk.strip("\n") for chunk in parts[1:]]

    h1 = H1_RE.search(preamble)
    base_title = h1.group(1).strip() if h1 else plan_path.stem.replace("-", " ")

    parsed: list[tuple[int, str, str, str]] = []
    for idx, chunk in enumerate(phase_chunks, start=1):
        m = PHASE_HEADER_RE.search(chunk)
        if not m:
            sys.exit(
                f"Phase chunk {idx} has no `## Phase N <separator> Name` header "
                f"(separator may be `:`, `-`, `–`, or `—`). "
                f"First 80 chars: {chunk.strip()[:80]!r}"
            )
        n = int(m.group(1))
        name = m.group(2).strip()
        if n != idx:
            sys.exit(
                f"Phase numbering mismatch: expected Phase {idx}, found Phase {n} "
                f"('{name}'). Renumber the plan before splitting."
            )
        slug = slugify(name)
        fname = f"phase-{n}-{slug}.md"
        parsed.append((n, name, fname, chunk))

    out_dir = plan_path.with_suffix("")
    if out_dir.exists():
        sys.exit(f"Output directory already exists: {out_dir}. Aborting to avoid clobbering.")
    out_dir.mkdir()

    # _index.md
    index_fm = (
        replace_title_field(frontmatter, f"{base_title} — Index")
        if frontmatter is not None
        else None
    )
    index_body_parts = [adjust_relative_links(preamble.rstrip()), "", "## Phases", ""]
    for n, name, fname, _ in parsed:
        index_body_parts.append(f"{n}. [Phase {n} — {name}](./{fname})")
    (out_dir / "_index.md").write_text(
        emit(index_fm, "\n".join(index_body_parts)),
        encoding="utf-8",
    )

    # phase files
    backlink = (
        f"**REQUIRED:** Read [{base_title} — Index](./_index.md) before any work. "
        "The index is the **global contract** — shared constraints, conditions, and "
        "protocols (e.g. regression gates, build cleanliness, test obligations) that "
        "apply uniformly to every phase. This file is the **task contract** — "
        "everything specific to this phase. Definition of done is the union of both."
    )
    for n, name, fname, chunk in parsed:
        promoted = promote_phase_header(chunk)
        adjusted = adjust_relative_links(promoted)
        with_backlink = inject_backlink(adjusted, backlink)
        phase_fm = (
            replace_title_field(frontmatter, f"{base_title} — Phase {n}: {name}")
            if frontmatter is not None
            else None
        )
        (out_dir / fname).write_text(emit(phase_fm, with_backlink), encoding="utf-8")

    new_index_path = out_dir / "_index.md"

    repo_root = find_repo_root(plan_path.parent)
    inbound_count = 0
    inbound_files: list[Path] = []
    if repo_root is not None:
        inbound_count, inbound_files = update_inbound_references(
            repo_root, plan_path, new_index_path, out_dir
        )

    if not keep_original:
        plan_path.unlink()

    print(f"Split {plan_path.name} -> {out_dir.name}/")
    print("  _index.md")
    for _, _, fname, _ in parsed:
        print(f"  {fname}")
    if not keep_original:
        print(f"Removed original: {plan_path.name}")
    if repo_root is None:
        print("No git repo root found; skipped inbound-reference scan.")
    elif inbound_count == 0:
        print("No inbound references to rewrite.")
    else:
        print(f"Rewrote inbound references in {inbound_count} file(s):")
        for f in inbound_files:
            try:
                rel = f.relative_to(repo_root)
            except ValueError:
                rel = f
            print(f"  {rel}")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("plan", help="Path to the plan markdown file.")
    ap.add_argument(
        "--keep",
        action="store_true",
        help="Preserve the original plan file (default: delete after split).",
    )
    args = ap.parse_args()

    plan_path = Path(args.plan).resolve()
    if not plan_path.is_file():
        sys.exit(f"Not a file: {plan_path}")
    if plan_path.suffix.lower() != ".md":
        sys.exit(f"Not a markdown file: {plan_path}")

    split_plan(plan_path, keep_original=args.keep)


if __name__ == "__main__":
    main()
