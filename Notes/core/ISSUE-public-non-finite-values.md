---
title: "Public functions return NaN or infinity, and green rows expect it"
type: issue
area: core
status: open
date: 2026-12-26
priority: high
---

# Public functions return NaN or infinity, and green rows expect it

Scope 47 says no public output double is NaN or infinite (SSC.D258), and SSC.D254 that NaN inputs are rejected. The
user holds both as they made them, and no test stays green against them (SSC.D612). These routes do otherwise
(SSC.F173, SSC.F196).

## Exhibit

| Route | Returned | Green rows that expect it |
|---|---|---|
| `canonicalise_for_solve`, a vertex of NaN or infinity (boundary 45) | a success holding it | 19 rows, listed below |
| `compute_boundary_scale`, an empty span | +infinity | `skeleton.geometry.measures.boundary_scale.empty_span_is_infinite` |
| The last public pass, a `max_offset` of NaN (events 14) | the NaN, kept | `skeleton.solve_stages.pipeline.public_doubles_of_a_graph` |
| A solve of the porch of SSC.F176 times 2^1010 | `solved, complete`, three causality magnitudes of NaN, and upstream's node 11 at (-inf, +inf) | none known |

The 19 rows are `skeleton.boundary.for_solve.vertex_checks_` followed by `outline_<value>_<axis>_<place>`, for a value
of `nan`, `inf` or `neg_inf`, an axis of `x` or `y` and a place of `first`, `middle` or `last`, and by
`two_vertices_with_nan`.

The rows' expectations were read, and the last route was run on this library's linux_gcc build at e34e6f7 and on
upstream at `6ae0121`, on 2026-12-26. The C++ coordinate was not printed: its drawing reports three lines not drawn. No
search has found a valid input that reaches a NaN `max_offset`.

A stage row that expects upstream's non-finite value inside the solve, such as
`skeleton.solve_stages.bisectors.max_offset.nan_source_offset_is_stored_nan`, is no defect: SSC.D258 leaves internal
values unchanged.

## Correct result

- `canonicalise_for_solve` refuses `non_finite_vertex` (SSC.D254).
- An empty span's scale is finite: 1, as node 10's plan said before a review changed it.
- No result of the last pass holds a NaN, and no solve returns one or an infinite position. Whether each is refused,
  absent or computed in unit space is the cure's to say, with [extreme scale](./ISSUE-extreme-scale-overflow.md).

Whether SSC.D258 also reaches the three measures that SSC.D345 lets check nothing, on an overflow or a non-finite
argument, and the conversions that check nothing, is the user's to confirm.

## The tests

When the freeze of SSC.D596 lifts the 21 rows assert the correct result and are known reds, a red is added for the
porch's route, and parity alone holds upstream's bits (SSC.D76, SSC.D612).
