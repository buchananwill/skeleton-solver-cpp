---
title: "No row shows the holed guard's order in solve_prepared"
type: issue
area: core
status: open
date: 2026-12-24
part_of: [holed-solver-decisions.md]
---

# No row shows the holed guard's order in solve_prepared

Node 8's decisions 35 and 36 fix an order inside `solve_prepared` in `solver/src/solve_pipeline.cpp`: the guard's call
stands after `drive_steps` and before `denormalise_graph`, and `complete` is read after the findings are pushed. No row
fails if the call goes, if it moves past `denormalise_graph`, or if `complete` moves before the push.

`skeleton.solve_stages.holed_guard.guard_leaves_the_graph_unchanged` is one of those rows. It calls
`find_violations_if_holed` itself on the solve's last snapshot, so with the call in `solve_prepared` deleted its findings
stay non-empty and the snapshot still equals the result.

`solve_prepared` has no header, so a row can only reach it by a whole solve. Until node 8's driver branch lands, every
holed solve ends with a blocking refusal, so `gather_diagnostics` pushes no finding and no output depends on the order.
Unit H11's rows show each function alone: the loop gate, the push and `is_complete`.

## Where it is shown

Both homes are in [the units file](./node8-solver-units.md), and this note is deleted when they stand.

- **Unit H13, scan 2072's row**, `skeleton.solve_stages.holed_driver.scan_2072_is_blocked_by_the_guard_alone`. That
  solve has nothing blocking but the guard's time-order finding (proof 14). The finding fails to appear if the call
  goes, and `complete` stays true if it is read before the push.
- **Unit H14, the bit comparison.** The call's place before `denormalise_graph` has no row. Its only evidence is the
  comparison of the 29 translated and 7 guard-blocked cases with upstream. That a moved call changes a bit of those cases
  is *(inferred)*, and nothing has measured it.
