"""Tests for the journal tools: python -m unittest test_journal (from this directory)."""

from __future__ import annotations

import csv
import io
import subprocess
import sys
import tempfile
import textwrap
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

import journal
import journal_migrate
from journal_format import FormatError, render_amendment, render_entry, wrap_markdown
from journal_model import Journal, ParseContext, numbering, parse_entries

HOUSE_ENTRY = """\
- **466. F98 routes decision 461's example work through two specs, both `proposed` for the user.**
  - **(C) is rewritten to take items 1 and 2.** As written it cannot hold them: its decision 6 keeps every sample, and
    it never touches the parser. The lead's proposals for the rewrite:
    - **A record repeated within an earlier record's range yields no output of its own,** tested against that earlier
      record's own output. So the sample stage reads records earliest first.
  - Neither spec is implemented without the user's approval.
  - **AMENDED by decision 467:** item 3's spec is deferred; only (C)'s rewrite goes ahead."""

FRONT = """\
---
title: "Test Arc: Session {n} Journal"
type: workflow
area: meta
status: active
date: 2026-11-0{n}
record_of: []
---

# Test Arc: Session {n} Journal

{preamble}

## Reading order for a fresh context

1. Read §2 of the previous session.

## 1. The arc's charter

Build the thing.

## 2. State as at bootstrap

- Measured at `abc`.

## 3. Operational manual

Nothing yet.

## 4. Next work

- Do the next thing, then revisit decision 4.

## 5. Open items

1. **First item.**
   - detail
2. **Second item.**
"""

SESSION_1 = FRONT.format(n=1, preamble="**This is the head of the thread**, the arc's first session.") + """
## 6. An interview (decision 1)

1. **Not an entry: this section is not an entry section.**

## Decisions

1. **An old-layout decision.** Its body.
2. **SUPERSEDED by decision 5.** Another.
   - nested
1. **A nested list item that repeats 1.**
**4 — A dash-layout decision.** Body.
### A group heading
Orphan text under the heading.

## Findings

- F1. **An old-layout finding.** Body.
- **F2 — A dash finding.**
3. **A bare number continuing the finding series.**
- **I3. A prefix outside the whitelist.**
"""

SESSION_2 = FRONT.format(n=2, preamble=(
    "**This is the head of the thread**, continuing [session 1](test-arc-journal-01.md). Decisions continue at 5 "
    "and findings at F4.")) + """
## Decisions

- **5. A new-layout decision,** with a tail.
  - a sub-bullet
- **F4. A finding filed under decisions.**
- **4. Below the declared start, so a nested item.**

## Findings

- **F5. A new-layout finding.**
- **F2. A finding number repeated from session 1.**
"""

BLOCK_ARC = """\
---
title: "Block Arc: Session 1 Journal"
type: workflow
area: meta
status: active
date: 2026-10-01
record_of: []
---

# Block Arc: Session 1 Journal

**This is the head of the thread**, the arc's first session.

## Decisions

- **N7-1. A block decision.**
- **N7-2. Another block decision.**

## Findings

- **F-N7-1. A block finding.**
"""

REGISTRY = """\
---
title: "Arc Code Registry"
type: technical-reference
area: meta
status: active
date: 2026-11-01
---

# Arc Code Registry

| Code | Slug | Directory | Claimed | Status |
|---|---|---|---|---|
| TA | test-arc | meta | 2026-11-01 | active |
| BK | blk-arc | meta | 2026-10-01 | active |
| NW | new-work | meta | 2026-11-07 | active |
"""


def make_repo(root: Path) -> Path:
    meta = root / "Notes" / "meta"
    meta.mkdir(parents=True)
    (root / "Notes" / "_schema.md").write_text("---\n---\n", encoding="utf-8")
    for name, text in [("test-arc-journal-01.md", SESSION_1), ("test-arc-journal-02.md", SESSION_2),
                       ("blk-arc-journal-01.md", BLOCK_ARC), ("arc-registry.md", REGISTRY)]:
        (meta / name).write_text(text, encoding="utf-8", newline="\n")
    return meta


def run(root: Path, *argv: str, stdin: str | None = None, arc: str | None = "test-arc", meta: Path | None = None):
    out = io.StringIO()
    saved = sys.stdin
    prefix = ["--root", str(root), "--date", "2026-11-07"]
    if arc:
        prefix += ["--arc", arc]
    if meta:
        prefix += ["--meta", str(meta)]
    try:
        sys.stdin = io.TextIOWrapper(io.BytesIO((stdin or "").encode("utf-8")), encoding="utf-8")
        with redirect_stdout(out), redirect_stderr(out):
            code = journal.main(prefix + list(argv))
    finally:
        sys.stdin = saved
    return code, out.getvalue()


class RepoCase(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.meta = make_repo(self.root)

    def tearDown(self):
        self.tmp.cleanup()

    def journal(self, name: str) -> Journal:
        return Journal.load(self.meta / name)

    def migrate(self) -> Path:
        out = self.root / "proposed"
        with redirect_stdout(io.StringIO()):
            journal_migrate.main([str(self.root / "Notes"), "--out", str(out), "--date", "2026-11-07"])
        return out / "Notes" / "meta"


# -- formatting ---------------------------------------------------------------------------------------------------


class WrapTests(unittest.TestCase):
    def test_rewrap_keeps_words_and_nesting(self):
        lines = HOUSE_ENTRY.split("\n")
        wrapped = wrap_markdown(lines)
        self.assertEqual(" ".join(wrapped).split(), " ".join(lines).split())
        self.assertTrue(all(len(line) <= 120 for line in wrapped))

        def bullets(block):
            return [l[: l.index("- ") + 2] for l in block if l.lstrip().startswith("- ")]

        self.assertEqual(bullets(wrapped), bullets(lines))

    def test_rewrap_is_idempotent(self):
        once = wrap_markdown(HOUSE_ENTRY.split("\n"))
        self.assertEqual(wrap_markdown(once), once)

    def test_code_span_is_never_split(self):
        for line in wrap_markdown(["x " * 52 + "`journal.py set state` end"]):
            self.assertEqual(line.count("`") % 2, 0, line)

    def test_continuation_never_opens_a_list(self):
        for line in wrap_markdown(["word " * 22 + "see - and 1. and # here"])[1:]:
            self.assertNotRegex(line, r"^\s*(?:[-*+#]|\d+\.)\s")


class RenderTests(unittest.TestCase):
    def test_id_goes_inside_an_authored_bold_claim(self):
        self.assertEqual(render_entry("12", "**The claim.** The rest."), ["- **12. The claim.** The rest."])

    def test_plain_first_line_becomes_the_bold_claim(self):
        self.assertEqual(render_entry("F4", "A claim."), ["- **F4. A claim.**"])

    def test_attribution_and_source(self):
        lines = render_entry("5", "**Ruled.** Body.", "The user, 2026-11-07: ", "a delegate")
        self.assertEqual(lines, ["- **5. The user, 2026-11-07: Ruled.** (a delegate) Body."])

    def test_bold_later_in_the_line_is_refused(self):
        with self.assertRaises(FormatError):
            render_entry("7", "Claim with **bold** inside.")

    def test_amendment(self):
        self.assertEqual(render_amendment("AMENDED", "decision 9", "why."), ["  - **AMENDED by decision 9:** why."])


# -- parsing (survey section 2, items 1 to 9) ---------------------------------------------------------------------


class ParserTests(RepoCase):
    def arc(self):
        return journal.Corpus.load(self.root / "Notes").arcs["test-arc"]

    def test_layouts_kinds_and_fakes(self):
        s1, s2 = self.arc().load_all()
        self.assertEqual([(e.kind, e.label) for e in s1.entries()],
                         [("D", "1"), ("D", "2"), ("D", "4"), ("F", "F1"), ("F", "F2"), ("F", "3")])
        self.assertEqual([(e.kind, e.label) for e in s2.entries()],
                         [("D", "5"), ("F", "F4"), ("F", "F5"), ("F", "F2")])

    def test_dash_claim(self):
        s1 = self.arc().load_all()[0]
        self.assertEqual(s1.entries()[2].claim(), "A dash-layout decision.")

    def test_heading_ends_an_entry(self):
        s1 = self.arc().load_all()[0]
        self.assertNotIn("Orphan text under the heading.", s1.entries()[2].lines)

    def test_dropped_and_ignored_are_recorded(self):
        arc = self.arc()
        arc.load_all()
        dropped = [text for _, _, text in arc.context.dropped]
        self.assertTrue(any("repeats 1" in t for t in dropped))
        self.assertTrue(any("Below the declared start" in t for t in dropped))
        self.assertTrue(any("I3." in t for _, _, t in arc.context.ignored))

    def test_misfiled_finding_keeps_its_kind(self):
        s2 = self.arc().load_all()[1]
        self.assertEqual((s2.entries()[1].kind, s2.entries()[1].section_kind), ("F", "D"))

    def test_bare_findings_in_an_arc_without_f_prefix(self):
        path = self.meta / "plain-journal-01.md"
        path.write_text("# P\n\n## Findings\n\n1. **One.**\n2. **Two.**\n", encoding="utf-8")
        entries = parse_entries(Journal.load(path), ParseContext(has_f_prefix=False))
        self.assertEqual([e.kind for e in entries], ["F", "F"])

    def test_numbering_takes_the_maximum_over_every_section(self):
        nums = numbering(self.arc().load_all())
        self.assertEqual((nums.decision_id(), nums.finding_id()), ("6", "F6"))

    def test_block_ids(self):
        blk = journal.Corpus.load(self.root / "Notes").arcs["blk-arc"].load_all()[0]
        self.assertEqual([(e.kind, e.label) for e in blk.entries()], [("D", "N7-1"), ("D", "N7-2"), ("F", "F-N7-1")])


# -- the id table and resolution ----------------------------------------------------------------------------------


class ResolutionTests(RepoCase):
    def test_canonical_located_and_bare_forms(self):
        code, out = run(self.root, "show", "TA.D4", "TA1.D4", "4")
        self.assertEqual(code, 0, out)
        self.assertEqual(out.count("== TA1.D4 = TA.D4"), 3)

    def test_a_repeated_number_is_ambiguous_without_the_table(self):
        code, out = run(self.root, "show", "TA.F2")
        self.assertEqual(code, 1)
        self.assertIn("ambiguous; name the session: TA1.F2, TA2.F2", out)

    def test_the_table_renumbers_the_repeat(self):
        meta = self.migrate()
        code, out = run(self.root, "show", "TA.F2", "TA.F6", "TA2.F2", meta=meta)
        self.assertEqual(code, 0, out)
        self.assertIn("== TA1.F2 = TA.F2", out)
        self.assertEqual(out.count("== TA2.F2 = TA.F6"), 2)

    def test_next_numbers_clear_the_table(self):
        meta = self.migrate()
        code, out = run(self.root, "finding", "--text", "**New.**", meta=meta)
        self.assertEqual(code, 0, out)
        self.assertIn("TA.F7 ->", out)

    def test_migration_rows_and_exceptions(self):
        meta = self.migrate()
        with (meta / "journal-ids.csv").open(encoding="utf-8", newline="") as handle:
            rows = {r["id"]: (r["file"], r["label"], r["occurrence"]) for r in csv.DictReader(handle)}
        self.assertEqual(rows["TA.F6"], ("meta/test-arc-journal-02.md", "F2", "1"))
        self.assertEqual(rows["BK.D2"], ("meta/blk-arc-journal-01.md", "N7-2", "1"))
        self.assertEqual(rows["BK.F1"], ("meta/blk-arc-journal-01.md", "F-N7-1", "1"))
        self.assertEqual(len(rows), 13)
        report = (meta.parent.parent / "journal-id-exceptions.md").read_text(encoding="utf-8")
        self.assertIn("## Renumbered (4)", report)
        self.assertIn("## Dropped as nested-list items (2)", report)


# -- writing ------------------------------------------------------------------------------------------------------


class WriteTests(RepoCase):
    def test_decision_expands_shorthand(self):
        code, out = run(self.root, "decision", "--user", stdin="**Ruled.** See @D4 and @BK.F1.")
        self.assertEqual(code, 0, out)
        text = (self.meta / "test-arc-journal-02.md").read_text(encoding="utf-8")
        self.assertIn("- **6. The user, 2026-11-07: Ruled.** See TA.D4 and BK.F1.", text)

    def test_unregistered_code_is_refused(self):
        code, out = run(self.root, "decision", "--text", "**X.** @ZZ.D1")
        self.assertEqual(code, 2)
        self.assertIn("no arc is registered as ZZ", out)

    def test_amend_by_full_id_lands_where_the_entry_stands(self):
        code, out = run(self.root, "amend", "TA.D1", "withdrawn", "--by", "@F4", "--text", "gone.")
        self.assertEqual(code, 0, out)
        self.assertIn("  - **WITHDRAWN by finding TA.F4:** gone.",
                      (self.meta / "test-arc-journal-01.md").read_text(encoding="utf-8"))

    def test_append_numbers_an_ordered_item(self):
        code, out = run(self.root, "append", "open", "--text", "#. **Third item.**")
        self.assertEqual(code, 0, out)
        self.assertIn("3. **Third item.**", (self.meta / "test-arc-journal-02.md").read_text(encoding="utf-8"))

    def test_append_numbers_every_ordered_item(self):
        code, out = run(self.root, "append", "open", stdin="#. **Third item.**\n#. **Fourth item.**\n")
        self.assertEqual(code, 0, out)
        text = (self.meta / "test-arc-journal-02.md").read_text(encoding="utf-8")
        self.assertIn("3. **Third item.**", text)
        self.assertIn("4. **Fourth item.**", text)
        self.assertNotIn("#. ", text)

    def test_set_numbers_ordered_items_from_one(self):
        code, out = run(self.root, "set", "next", stdin="#. **First.**\n  - a sub-bullet\n#. **Second.**\n")
        self.assertEqual(code, 0, out)
        text = (self.meta / "test-arc-journal-02.md").read_text(encoding="utf-8")
        self.assertIn("1. **First.**", text)
        self.assertIn("2. **Second.**", text)
        self.assertNotIn("#. ", text)


class LiftTests(RepoCase):
    def test_lift_moves_the_entry_and_resolution_follows(self):
        code, out = run(self.root, "lift", "TA.D5", "--to", "Notes/meta/meta-ledger.md")
        self.assertEqual(code, 0, out)
        ledger = (self.meta / "meta-ledger.md").read_text(encoding="utf-8")
        self.assertIn("- **TA.D5. A new-layout decision,** with a tail.", ledger)
        self.assertIn("  - *Origin:* [session 2](test-arc-journal-02.md), lifted 2026-11-07.", ledger)
        self.assertIn("  - a sub-bullet", ledger)
        stub = (self.meta / "test-arc-journal-02.md").read_text(encoding="utf-8")
        self.assertIn("LIFTED to [meta-ledger.md](meta-ledger.md) on 2026-11-07** as TA.D5", stub)
        self.assertNotIn("  - a sub-bullet", stub)
        code, out = run(self.root, "show", "TA.D5")
        self.assertIn("(lifted: Notes/meta/meta-ledger.md", out)

    def test_a_superseded_entry_needs_force(self):
        code, out = run(self.root, "lift", "TA.D2", "--to", "Notes/meta/meta-ledger.md")
        self.assertEqual(code, 2)
        self.assertIn("SUPERSEDED", out)
        code, out = run(self.root, "lift", "TA.D2", "--to", "Notes/meta/meta-ledger.md", "--force")
        self.assertEqual(code, 0, out)


class ReadTests(RepoCase):
    def test_refs_exact_and_approximate(self):
        skills = self.root / ".claude" / "skills" / "x"
        skills.mkdir(parents=True)
        (skills / "SKILL.md").write_text("Cites TA.D4.\n", encoding="utf-8")
        (self.meta / "other.md").write_text("---\n---\nSee TA1.D4 here.\n", encoding="utf-8")
        code, out = run(self.root, "refs", "TA.D4")
        self.assertEqual(code, 0, out)
        self.assertIn(".claude/skills/x/SKILL.md:1", out)
        self.assertIn("Notes/meta/other.md:3", out)
        self.assertIn("revisit decision 4", out)
        self.assertIn("2 exact", out)

    def test_verify(self):
        code, out = run(self.root, "verify")
        self.assertIn("test-arc-journal-01.md still claims to be the head", out)
        self.assertIn("D gaps: 3", out)
        self.assertIn("F2 unresolved duplicate: TA1.F2, TA2.F2", out)

    def test_index_prints_canonical_ids(self):
        code, out = run(self.root, "index", "--all")
        self.assertIn("TA.D4  s1", out)
        self.assertIn("[SUPERSEDED by 5]", out)


class OpenTests(RepoCase):
    def test_open_moves_the_head(self):
        code, out = run(self.root, "open", "--reason", "a compaction")
        self.assertEqual(code, 0, out)
        new = " ".join((self.meta / "test-arc-journal-03.md").read_text(encoding="utf-8").split())
        self.assertIn("Decisions continue at 6 and findings at F6, cited project-wide as TA.D6 and TA.F6.", new)
        self.assertIn("Do the next thing", new)
        self.assertIn("**Not yet measured.**", new)
        old = " ".join((self.meta / "test-arc-journal-02.md").read_text(encoding="utf-8").split())
        self.assertIn("**Superseded as head by [session 3](test-arc-journal-03.md),** closed at a compaction", old)

    def test_open_closes_a_first_session(self):
        code, out = run(self.root, "open", "--new", "new-work", "--title", "New Work", "--area", "meta", arc=None)
        self.assertEqual(code, 0, out)
        code, out = run(self.root, "open", "--reason", "a compaction", arc="new-work")
        self.assertEqual(code, 0, out)
        self.assertNotIn("by hand", out)
        old = " ".join((self.meta / "new-work-journal-01.md").read_text(encoding="utf-8").split())
        self.assertNotIn("This is the head of the thread", old)
        self.assertIn("**Superseded as head by [session 2](new-work-journal-02.md),** closed at a compaction", old)
        self.assertIn(". This was the arc's first session. Decisions start at 1", old)
        code, out = run(self.root, "verify", arc="new-work")
        self.assertNotIn("still claims to be the head", out)

    def test_open_closes_a_head_whose_wording_was_edited(self):
        path = self.meta / "test-arc-journal-02.md"
        text = path.read_text(encoding="utf-8")
        self.assertIn("**This is the head of the thread**, continuing", text)
        path.write_text(text.replace("**This is the head of the thread**, continuing",
                                     "**This is the head of the thread.** It follows"), encoding="utf-8")
        code, out = run(self.root, "open", "--reason", "a compaction")
        self.assertEqual(code, 0, out)
        old = " ".join(path.read_text(encoding="utf-8").split())
        self.assertNotIn("This is the head of the thread", old)
        self.assertIn("**Superseded as head by [session 3](test-arc-journal-03.md),**", old)
        self.assertIn(". It follows [session 1]", old)

    def test_open_refuses_an_unregistered_arc(self):
        (self.meta / "loose-journal-01.md").write_text(SESSION_1, encoding="utf-8")
        code, out = run(self.root, "open", arc="loose")
        self.assertEqual(code, 2)
        self.assertIn("claim a code first", out)

    def test_open_new_arc(self):
        code, out = run(self.root, "open", "--new", "new-work", "--title", "New Work", "--area", "meta", arc=None)
        self.assertEqual(code, 0, out)
        text = " ".join((self.meta / "new-work-journal-01.md").read_text(encoding="utf-8").split())
        self.assertIn("cited project-wide as NW.D1 and NW.F1", text)
        code, out = run(self.root, "open", "--new", "unclaimed", "--title", "U", "--area", "meta", arc=None)
        self.assertEqual(code, 2)


# -- claiming, in a throwaway git repo ----------------------------------------------------------------------------


def git(repo: Path, *argv: str) -> str:
    return subprocess.run(["git", *argv], cwd=repo, capture_output=True, text=True, check=True).stdout.strip()


class ClaimTests(RepoCase):
    def setUp(self):
        super().setUp()
        self.repo = self.root
        git(self.repo, "init", "-q", "-b", "main")
        git(self.repo, "config", "user.name", "Test")
        git(self.repo, "config", "user.email", "test@example.com")
        git(self.repo, "config", "core.autocrlf", "false")
        git(self.repo, "add", "-A")
        git(self.repo, "commit", "-q", "-m", "seed")
        git(self.repo, "switch", "-q", "-c", "feature/arc-work")

    def test_claim_merges_the_row_into_main(self):
        code, out = run(self.repo, "claim", "fresh-arc", "FA", "--dir", "meta", "--trailer", "Co-Authored-By: X",
                        arc=None)
        self.assertEqual(code, 0, out)
        self.assertIn("| FA | fresh-arc | meta | 2026-11-07 | active |",
                      git(self.repo, "show", "main:Notes/meta/arc-registry.md"))
        self.assertEqual(git(self.repo, "log", "main", "-1", "--format=%s"),
                         "Merge docs/claim-arc-fresh-arc: claim arc code FA for fresh-arc")
        self.assertIn("Co-Authored-By: X", git(self.repo, "log", "main", "-1", "--format=%b"))
        self.assertEqual(git(self.repo, "branch", "--list", "docs/claim-arc-fresh-arc"), "")
        self.assertEqual(git(self.repo, "branch", "--show-current"), "feature/arc-work")
        self.assertIn("| FA |", (self.meta / "arc-registry.md").read_text(encoding="utf-8"))

    def test_a_taken_code_is_refused(self):
        code, out = run(self.repo, "claim", "other-arc", "TA", arc=None)
        self.assertEqual(code, 2)
        self.assertIn("TA is taken by test-arc", out)

    def test_main_held_elsewhere_prints_the_commands(self):
        git(self.repo, "worktree", "add", "-q", str(self.root.parent / (self.root.name + "-wt")), "main")
        try:
            code, out = run(self.repo, "claim", "fresh-arc", "FA", arc=None)
            self.assertEqual(code, 1)
            self.assertIn("git switch main was refused", out)
            self.assertIn("git merge --no-ff docs/claim-arc-fresh-arc", out)
            self.assertEqual(git(self.repo, "branch", "--show-current"), "feature/arc-work")
            self.assertEqual(git(self.repo, "branch", "--list", "docs/claim-arc-fresh-arc"), "")
            self.assertNotIn("| FA |", git(self.repo, "show", "main:Notes/meta/arc-registry.md"))
            self.assertEqual(git(self.repo, "status", "--porcelain"), "")
        finally:
            git(self.repo, "worktree", "remove", "--force", str(self.root.parent / (self.root.name + "-wt")))


# -- rule serials -------------------------------------------------------------------------------------------------


RULESET_REGISTRY = """\
---
title: "Ruleset Registry"
---

| Code | Skill | Scope | Path |
|---|---|---|---|
| RS | rs-skill | project | .claude/skills/rs-skill |
"""

RULE_SKILL = """\
---
name: rs-skill
description: a test ruleset
---

# RS

- **[RS.R1 first-rule]** Do the first thing. It matters.
  - Exception: when it does not.

  - A second nested item after a blank line.
- **[RS.R2 no-std-function]** *(enforced)* Never use std::function, because it
  breaks under relocation. A second sentence.
- **[RS.R3 old-rule]** *(retired: RS.R1)* The old way.

Prose that cites RS.R1 first-rule.

```markdown
- **[RS.R9 fenced-example]** Not a rule, because it is fenced.
```
"""

RULE_DETAILS = """\
# Details

### [RS.R1 first-rule]

Why the first rule exists.

#### A sub-heading inside the detail

More reasons.

### Another topic

Not part of the detail.
"""

CLANG_RULES = """\
Namespace: test
Rulesets:
- Name: skeleton-solver-style
  Severity: Error
  Rules:
  - no-std-function
  - no-anonymous-namespace

Rules:
- Name: no-std-function
  Matcher: a
- Name: no-anonymous-namespace
  Matcher: b
"""


class RuleFixture(RepoCase):
    def setUp(self):
        super().setUp()
        (self.meta / "ruleset-registry.md").write_text(RULESET_REGISTRY, encoding="utf-8", newline="\n")
        self.skill = self.root / ".claude" / "skills" / "rs-skill"
        (self.skill / "references").mkdir(parents=True)
        (self.skill / "SKILL.md").write_text(RULE_SKILL, encoding="utf-8", newline="\n")
        (self.skill / "references" / "details.md").write_text(RULE_DETAILS, encoding="utf-8", newline="\n")
        (self.root / "Source").mkdir()
        (self.root / "Source" / ".clang-rules").write_text(CLANG_RULES, encoding="utf-8", newline="\n")

    def write(self, relative: str, text: str) -> Path:
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8", newline="\n")
        return path


class RuleTests(RuleFixture):
    def test_show_prints_the_statement_with_its_nested_items(self):
        code, out = run(self.root, "show", "RS.R1", arc=None)
        self.assertEqual(code, 0, out)
        self.assertIn("== RS.R1 first-rule (.claude/skills/rs-skill/SKILL.md:8) ==", out)
        self.assertIn("Exception: when it does not.", out)
        self.assertIn("A second nested item after a blank line.", out)
        self.assertNotIn("RS.R2", out)

    def test_show_why_appends_the_detail_block_to_its_end(self):
        code, out = run(self.root, "show", "RS.R1", "--why", arc=None)
        self.assertEqual(code, 0, out)
        self.assertIn("== detail (.claude/skills/rs-skill/references/details.md:3) ==", out)
        self.assertIn("More reasons.", out)
        self.assertNotIn("Not part of the detail.", out)

    def test_show_why_without_a_detail_block(self):
        code, out = run(self.root, "show", "RS.R2", "--why", arc=None)
        self.assertEqual(code, 0, out)
        self.assertIn("no detail block", out)

    def test_show_a_retired_rule_prints_its_successor(self):
        code, out = run(self.root, "show", "RS.R3", arc=None)
        self.assertEqual(code, 0, out)
        self.assertIn("== RS.R3 old-rule", out)
        self.assertIn("== RS.R1 first-rule", out)

    def test_a_fenced_statement_is_not_a_rule(self):
        code, out = run(self.root, "show", "RS.R9", arc=None)
        self.assertEqual(code, 1)
        self.assertIn("RS holds no R9 (next free is RS.R4)", out)

    def test_show_mixes_rule_and_journal_ids(self):
        code, out = run(self.root, "show", "RS.R2", "TA.D4")
        self.assertEqual(code, 0, out)
        self.assertIn("== RS.R2 no-std-function", out)
        self.assertIn("== TA1.D4 = TA.D4", out)

    def test_a_rule_id_with_a_session_is_refused(self):
        with self.assertRaises(journal.JournalError):
            journal.Corpus.load(self.root / "Notes").normalise("RS3.R1", None)

    def test_rules_lists_current_rules_by_default(self):
        code, out = run(self.root, "rules", "RS", arc=None)
        self.assertEqual(code, 0, out)
        self.assertIn("RS.R1", out)
        self.assertIn("Do the first thing.", out)
        self.assertNotIn("It matters.", out)
        self.assertIn("(enforced)", out)
        self.assertIn("Never use std::function, because it breaks under relocation.", out)
        self.assertNotIn("A second sentence.", out)
        self.assertNotIn("RS.R3", out)

    def test_rules_filters(self):
        _, retired = run(self.root, "rules", "RS", "--retired", arc=None)
        self.assertIn("(retired: RS.R1)", retired)
        _, enforced = run(self.root, "rules", "RS", "--enforced", arc=None)
        self.assertIn("RS.R2", enforced)
        self.assertNotIn("RS.R1", enforced)
        _, by_file = run(self.root, "rules", "RS", "--file", "details.md", arc=None)
        self.assertIn("no rules match", by_file)
        _, nxt = run(self.root, "rules", "RS", "--next", arc=None)
        self.assertEqual(nxt.strip(), "RS.R4")

    def test_cite_check(self):
        path = self.write("review.md", "F1 a.cpp:3 RS.R1 first-rule\nF2 a.cpp:4 RS.R1 wrong-label\n"
                                       "F3 a.cpp:5 RS.R1 — no label\nF4 a.cpp:6 RS.R7 missing-rule\n"
                                       "F5 a.cpp:7 RS.R3 old-rule\nF6 a.cpp:8 XY.R1 unknown-set\n")
        code, out = run(self.root, "cite-check", str(path), arc=None)
        self.assertEqual(code, 1, out)
        self.assertIn("review.md:2: RS.R1 is labelled 'wrong-label', but its label is 'first-rule'", out)
        self.assertIn("review.md:3: RS.R1 is cited without its label (first-rule)", out)
        self.assertIn("review.md:4: RS.R7: RS holds no R7", out)
        self.assertIn("review.md:5: RS.R3 old-rule is retired; its successor is RS.R1", out)
        self.assertIn("review.md:6: no ruleset is registered as XY", out)
        self.assertNotIn("review.md:1:", out)
        self.assertIn("4 citation error(s)", out)

    def test_cite_check_passes_on_the_ruleset_itself(self):
        code, out = run(self.root, "cite-check", str(self.skill / "SKILL.md"), str(self.skill / "references" /
                                                                                  "details.md"), arc=None)
        self.assertEqual(code, 0, out)

    def test_verify_rules_passes_and_lists_uncited_clang_rules(self):
        code, out = run(self.root, "verify", "--rules", arc=None)
        self.assertEqual(code, 0, out)
        self.assertIn("info skeleton-solver-style rules no *(enforced)* statement cites: no-anonymous-namespace", out)
        self.assertIn("rules per ruleset: RS 3", out)

    def test_verify_rules_failures(self):
        broken = RULE_SKILL + (
            "- **[RS.R1 duplicate-number]** Again.\n"
            "- **[RS.R5 first-rule]** A gap before it and a reused label.\n"
            "- **[RS.R6 Bad_Label]** Not kebab-case.\n"
            "- **[RS.R7 far-too-many-words-here]** Five words.\n"
            "- **[RS.R8 not-a-clang-rule]** *(enforced)* Unknown to the compiler.\n"
            "- **[RS.R9 points-nowhere]** *(retired: RS.R40)* Dead end.\n"
            "- **[ZZ.R1 foreign]** Another ruleset's anchor.\n"
            "\n### [RS.R2 wrong-label]\n\nMismatched.\n\n### [RS.R30 orphan]\n\nNo statement.\n")
        (self.skill / "SKILL.md").write_text(broken, encoding="utf-8", newline="\n")
        code, out = run(self.root, "verify", "--rules", arc=None)
        self.assertEqual(code, 1, out)
        for expected in ["RS.R1 has 2 statements", "RS numbering has gaps: R4", "label 'first-rule' is used by RS.R1, "
                         "RS.R5", "RS.R6 label 'Bad_Label' is not kebab-case", "RS.R7 label 'far-too-many-words-here' "
                         "has more than 4 words", "RS.R8 is *(enforced)* but 'not-a-clang-rule' is not a rule Name",
                         "RS.R9 is retired to RS.R40, which does not resolve", "anchors a ZZ rule inside ruleset RS",
                         "detail block RS.R2 at SKILL.md:", "is labelled 'wrong-label'",
                         "detail block RS.R30 at SKILL.md:"]:
            self.assertIn(expected, out)

    def test_verify_rules_refuses_a_code_shared_with_an_arc(self):
        (self.meta / "ruleset-registry.md").write_text(RULESET_REGISTRY.replace("| RS | rs-skill", "| TA | rs-skill"),
                                                       encoding="utf-8", newline="\n")
        code, out = run(self.root, "verify", "--rules", arc=None)
        self.assertEqual(code, 1, out)
        self.assertIn("TA: the code is also an arc code", out)

    def test_a_missing_user_scope_ruleset_names_its_path(self):
        (self.meta / "ruleset-registry.md").write_text(
            RULESET_REGISTRY + f"| US | user-skill | user | {(self.root / 'absent').as_posix()} |\n",
            encoding="utf-8", newline="\n")
        code, out = run(self.root, "show", "US.R1", arc=None)
        self.assertEqual(code, 1)
        self.assertIn("ruleset US (user-skill, user scope) is registered at", out)
        self.assertIn("which is missing here", out)

    def test_refs_lists_full_id_citations(self):
        self.write("Notes/meta/note.md", "---\n---\nSee RS.R1 first-rule here, and RS.R12 elsewhere.\n")
        code, out = run(self.root, "refs", "RS.R1", arc=None)
        self.assertEqual(code, 0, out)
        self.assertIn("Notes/meta/note.md:3", out)
        self.assertIn(".claude/skills/rs-skill/SKILL.md:", out)


class RuleClaimTests(RuleFixture):
    def setUp(self):
        super().setUp()
        git(self.root, "init", "-q", "-b", "main")
        git(self.root, "config", "user.name", "Test")
        git(self.root, "config", "user.email", "test@example.com")
        git(self.root, "config", "core.autocrlf", "false")
        git(self.root, "add", "-A")
        git(self.root, "commit", "-q", "-m", "seed")
        git(self.root, "switch", "-q", "-c", "feature/arc-work")

    def test_claim_refuses_a_ruleset_code(self):
        code, out = run(self.root, "claim", "rule-arc", "RS", arc=None)
        self.assertEqual(code, 2)
        self.assertIn("RS is the ruleset code of rs-skill", out)


if __name__ == "__main__":
    unittest.main()
