---
title: "No row can fail on the known-defect label's edited-case condition"
type: issue
area: core
status: open
date: 2026-12-22
---

# No row can fail on the known-defect label's edited-case condition

`compose_report` in `demo/interaction/src/compose_report.cpp` labels a case of the known-defect roster only where the
record is shown (`get_shown_origin`), so an edited case carries no label ([node 9](./interactive-demo-decisions.md),
decisions 11 and 13).

## Why no row reaches it

Before node 7 an edited case has no outcome: nothing solves the input, and `get_shown_outcome` gives nothing. The report
is then `not solved` and returns before the label is considered, so the row
`known_defect_edited_case_shows_no_record_and_no_label` of `tests/interactive_demo_inspection_report_rows.cpp` passes
with or without the condition.

## What closes it

Once node 7's solve runs in the demo (node 9 units 16 to 20), an edited case has a solved outcome, and the same row
asserts its report with no label line.
