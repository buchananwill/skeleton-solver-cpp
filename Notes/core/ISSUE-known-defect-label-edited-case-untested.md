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

The row's edited fixture has no solved outcome, so `get_shown_outcome` gives nothing. The report
is then `solving` and returns before the label is considered, so the row
`known_defect_edited_case_shows_no_record_and_no_label` of `tests/interactive_demo_inspection_report_rows.cpp` passes
with or without the condition.

## What closes it

Node 7's solve runs in the demo since node 9's units 16 to 20, so the fixture can take a solved outcome and the same row
can assert its report with no label line. That change is not made.
