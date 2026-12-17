---
name: journal
description: >
  Read and write session journals (Notes/**/<slug>-journal-NN.md) and cite any decision or finding by its
  project-wide id, through Scripts/journal.py. Use for every journal operation: bootstrapping from a journal,
  looking up or citing a decision or finding (MB.D478, MLS.F150), recording a decision, finding or amendment,
  updating a journal section, opening the next session's journal or a new arc, claiming an arc code, lifting an
  entry into a ledger, and auditing a journal chain. Use alongside the arc-lead skill, which says what to record;
  this skill says how. Do NOT use for specs, issues or visions, which follow notes-protocol.
---

# Journals

`python Scripts/journal.py <command>`. Every write prints one line naming the file and lines it touched, and never
echoes the text. Every read prints only the slice asked for.

## Ids

- **An entry's id is `{CODE}.{D|F|Q}{n}`**: `MB.D478` is decision 478 of the arc whose code is `MB`. The arc codes are
  in [arc-registry.md](../../../Notes/meta/arc-registry.md).
- **`MB10.D478` is the same entry with its session named.** It is needed only where a legacy number repeats inside an
  arc, and `show` and `verify` say when.
- **Text written through the script cites with shorthand:** `@D447` expands to the current arc's `MB.D447`, and
  `@MBC.D165` to itself. The file always holds the full id, so `grep MB.D447` and `git log --grep MB.D447` find
  every citation.
- **Entries written before the registry** keep their own labels in their files (`312.`, `F54`, `C165`). The id table,
  `Notes/meta/journal-ids.csv`, maps them, and the script reads both. The table is generated, never edited by hand.

## Reading

| Need | Command |
|---|---|
| Bootstrap a session | `brief` (head path, next ids, preamble, reading order, §2 §4 §5) |
| One or more entries, any arc | `show MB.D459 MLS.F150 459` (a bare id means the current arc) |
| One section | `section manual -s 9` (aliases: reading, charter, state, manual, next, open) |
| A catalogue of claims | `index` (head), `index --all`, `index --since MB.D450`, `index --marked` (amended or struck) |
| A phrase | `find "split event"`, or `find "..." --all-arcs` for the whole project |
| Who cites an entry | `refs MB.D447`: exact ids in Notes, skills and git log, then legacy forms, marked approximate |
| The chain's health | `verify`, or `verify --all-arcs` |

A journal is never read whole: `show`, `section` and `find` cover every lookup.

## Writing

Text goes on stdin (a Bash heredoc), with `--text` for one line, or with `--file` after a Write. Write one line per
paragraph or bullet; the script wraps at 120 columns. The first line is the claim: open it with a bold span
(`**Claim.** rest`), or write it plain and the whole line becomes bold.

```bash
python Scripts/journal.py decision --user <<'EOF'
**the public API reports refusals as values,** following @D4's rule.
- Their names come from @F2's upstream roster.
EOF
```

| Act | Command |
|---|---|
| A decision | `decision`, with `--user` for the user's ruling (dated today) |
| A finding | `finding --source "a read-only diagnosis delegate, 2026-11-07"` |
| Amend, supersede, withdraw, strike, disprove | `amend MB.D466 AMENDED --by @D467 --text "why"`, or `--by-user` |
| Replace a section | `set state`, `set next`, `set reading` |
| Add to a section | `append open --text "#. **Item.**"` (`#.` takes the list's next number) |

Every line that opens with `#. ` is numbered, in `set` (from 1) and in `append` (from the list's next number), so a
whole ordered list can be written without counting.

- Decisions and findings only grow: an entry is changed by an amendment where it stands, never by rewriting it.
- The script numbers every entry, and the number is the arc's maximum plus one over every journal and the id table.

## Sessions and arcs

- **Next session:** `open --reason "a compaction"`. It writes the new journal (§1, §3, §4 and §5 carried, §2 marked
  "Not yet measured", a fresh reading order), marks the old head "Superseded as head by", points this worktree at the
  arc, and runs the notes check. Then measure the state and `set state`.
- **A new arc** needs a code on `main` before its first journal:
  1. `claim <slug> <CODE> --dir <Notes subdir> --trailer "<each commit trailer line>"`. It refuses a code already in
     the registry, closed arcs included. Otherwise it merges the registry row into `main` through
     `docs/claim-arc-<slug>` and merges `main` back into the current branch. When the index holds staged changes, or
     `git switch main` is refused, it leaves the tree as it found it, prints the commands, and the user says where the
     claim merges.
  2. `open --new <slug> --title "<Arc name>" --area <area> [--record-of <doc>]`.
- `use <slug>` sets this worktree's default arc; `--arc <slug or code>` overrides it for one call.

## Lifting into a ledger

An entry worth keeping beyond its arc moves to a curated document:

```
python Scripts/journal.py lift MB.D474 --to Notes/core/core-ledger.md
```

- The entry, with its amendments, lands under its full id with an origin line, and the journal keeps a stub naming
  where it went. Every citation still resolves: `show` finds a full-id heading anywhere under `Notes/` first.
- An entry marked superseded, struck, withdrawn or disproved needs `--force`, so a reversed ruling is promoted only on
  purpose.
- The ledger convention is `Notes/<area>/<area>-ledger.md`. Promotion from a ledger into a skill is the user's call.

## When the script refuses

Each refusal says what to do instead. An error naming an ambiguous id lists its located forms: pick one.
