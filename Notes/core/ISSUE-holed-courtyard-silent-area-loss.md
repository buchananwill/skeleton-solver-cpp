---
title: "A holed courtyard solves complete with no diagnostic and loses area"
type: issue
area: core
status: open
date: 2026-12-26
priority: high
---

# A holed courtyard solves complete with no diagnostic and loses area

Upstream returns one cell of the holed sweep as complete with no diagnostic although its skeleton is wrong. It is outside
the 42 bad cells that node 8's approved count names (SSC.F177, SSC.D618).

## Exhibit

`sweep_holed/holed_holed_d_the_courtyard_with_wings_jitter1x_s2`, whose committed record holds `complete 1` and
`diagnostics 0`. Session 15's audit measured its faces 4.5% short of the input's area, with a wall that no face walks.
The lead read the record and did not measure the area again. This library solves no holed input before node 8's H13.

## Correct result

Every wall has its face and the faces cover the input's area, or the solve does not report complete without a signal.

## Where it is pinned

The cell's soundness row asserts the correct result and is a known red, with no step row
([holed proof](./holed-solver-proof-decisions.md), decisions 11 and 16):

- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_d_the_courtyard_with_wings_jitter1x_s2`
