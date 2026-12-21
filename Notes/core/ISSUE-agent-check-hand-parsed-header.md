---
title: "agent-check parses front matter by hand"
type: issue
area: core
status: open
date: 2026-12-21
part_of: [foundation-decisions.md]
---

# agent-check parses front matter by hand

`Scripts/agent_context.py` reads an agent or skill header by splitting the file at `---` and scanning its lines for
`name:` and `description:` (`header_is_valid`, `has_description`). The notes tooling reads front matter through
`Scripts/get_frontmatters.py` (`read_frontmatter`), which parses it as YAML and so needs PyYAML. Two parsers of one
format can disagree, and the hand-written one covers only the spellings of a description that its tests list: plain,
quoted, a block scalar with its indicators, and an indented plain scalar.

`agent-check` takes no dependency on PyYAML by decision (SSC.D364): it must run from a plain Python (foundation decision
96). So the two stay apart for now.

**Correct result:** one reading of front matter that `agent-check` and the notes tooling share, whether by a small
parser that needs no package, by PyYAML becoming a stated dependency of every operation, or by `agent-check` keeping its
reading with a test that proves it agrees with PyYAML's on every header in `.claude/`. Which of these is a design
decision for the user.

To reproduce a disagreement, write an agent header whose `description` is a YAML form that `has_description` does not
list, such as an aliased or tagged value, and compare `agent-check` with `read_frontmatter`.
