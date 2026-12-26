---
title: "Public functions return NaN or infinity, and green rows expect it"
type: issue
area: core
status: open
date: 2026-12-26
priority: high
---

# Public functions return NaN or infinity, and green rows expect it

Scope 47 says no public output double is NaN or infinite, without exception (SSC.D258), and SSC.D254 that NaN inputs are
rejected. These routes do otherwise (SSC.F172, SSC.F173, SSC.F175). The infinite causality magnitude has
[its own note](./ISSUE-extreme-scale-overflow.md).

## Exhibit

| Route | Returned | Green row that expects it |
|---|---|---|
| `canonicalise_for_solve`, a NaN vertex (boundary 45) | a success holding NaN | `skeleton.boundary.for_solve.vertex_checks_outline_nan_x_middle` |
| `compute_boundary_scale`, an empty span | +infinity | `skeleton.geometry.measures.boundary_scale.empty_span_is_infinite` |
| A bisector's `max_offset` from a NaN source (events 14) | a stored NaN, which `settle_public_doubles` keeps | `skeleton.solve_stages.bisectors.max_offset.nan_source_offset_is_stored_nan` |
| A causality magnitude from a NaN travel (single-loop 37) | NaN | none known |

The first three rows passed on this library's linux_gcc build at e34e6f7 on 2026-12-26. Whether a valid input reaches the
last two routes through a solve is unknown.

## Correct result

A named refusal or a stated finite or absent value, as the user rules for each route, with no NaN or infinity returned.

## The tests

The three rows pass on the defect, against SSC.D76. Turning them, and any known red in their place, waits on the user's
ruling and on the code freeze of SSC.D596.
