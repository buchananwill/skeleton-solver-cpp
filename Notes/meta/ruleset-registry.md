---
title: "Ruleset Registry"
type: technical-reference
area: meta
status: active
date: 2026-12-17
---

# Ruleset Registry

Every skill whose rules carry citable serials. A rule's id is `{CODE}.R{n}`, and it is always cited with its label.
`python Scripts/journal.py show <id>` prints a rule, `rules <CODE>` lists a ruleset, and `verify --rules` checks every
ruleset below.

Rows are only ever added, and a ruleset code may not repeat an arc code in [the arc registry](./arc-registry.md). A
project-scope path is relative to the repository root. A user-scope path is under the home directory, so it resolves
only on a machine that has that skill installed.

| Code | Skill | Scope | Path |
|---|---|---|---|
| CPS | cpp-style | project | .claude/skills/cpp-style |
| CSAFE | cpp-safety | project | .claude/skills/cpp-safety |
| CT | cpp-testing | project | .claude/skills/cpp-testing |
| LE | low-entropy-design | project | .claude/skills/low-entropy-design |
| SF | spec-fidelity | project | .claude/skills/spec-fidelity |
| TS | typescript-style | project | .claude/skills/typescript-style |
| TSAFE | typescript-safety | project | .claude/skills/typescript-safety |
