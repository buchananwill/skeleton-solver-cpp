---
title: "Reflexness read from the weighted direction misclassifies a convex corner"
type: issue
area: core
status: open
date: 2026-12-21
---

# Reflexness read from the weighted direction misclassifies a convex corner

The weighted bisector follows the direction of the moving vertex. Different wall speeds can tilt it past the
perpendicular to its clockwise parent even at a convex corner. The dot test then calls that corner reflex.
[Events decision 12](./single-loop-events-decisions.md) keeps the upstream predicate until parity.

## Exhibit

Use the clockwise quadrilateral (0, 0), (0, 2), (4, 2), (4, -3) with wall weights (1, 1, 1, 0.2). At vertex 0 the
clockwise parent is wall 0 with basis (0, 1) and the widdershins parent is wall 3 with basis (-0.8, 0.6).
The incoming and outgoing wall steps (-4, 3) and (0, 2) have cross product -8, a convex turn in this winding.

## What the pin returns

Source trace on 2026-12-21 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, under
`packages/core/src/straight-skeleton/`.

1. `algorithm-helpers.ts` passes the clockwise basis and negated widdershins basis to
   `core-functions.ts`'s `makeWeightedBisectedBasis`. The sum is `0.2 * (0, 1) + 1 * (0.8, -0.6)`. Normalising
   it gives (0.894427190999916, -0.4472135954999579). The rate against wall 0 is positive, so the sign stays.
2. `solver-context.ts`'s `isReflexEdge` takes the dot with (0, 1). The result is -0.4472135954999579, so it
   returns true.

## Correct result

`is_reflex` must return false at this convex vertex. The known red
`skeleton.solve_stages.state.is_reflex.weighted_convex_vertex_0` supplies the traced basis by hand to isolate
the predicate. The oracle records no `is_reflex` value, so only the source trace gives upstream's value on this hand
state, and parity with it is unproved (SSC.D311, CT.R15).

## Upstream's note and tests

- `docs/notes/ISSUE-skeleton-weighted-edge-runs-backwards-in-time.md` describes the same dot test under mechanism B.
  Its examples 1 and 2b show the opposite misclassification, a reflex corner called convex.
- `packages/core/tests/straight-skeleton/weighted-time-order.test.ts` checks whole solves for completion and
  backwards travel. [Weighted splits missed](./ISSUE-weighted-split-missed.md) records those measurements.
