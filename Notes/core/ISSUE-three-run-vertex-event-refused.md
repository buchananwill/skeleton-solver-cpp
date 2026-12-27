---
title: "A valid vertex event of three runs across two rings is refused"
type: issue
area: core
status: open
date: 2026-12-17
---

# A valid vertex event of three runs across two rings is refused

Three bisectors of two rings meet at one point, two runs on one ring and one on the other. The solver pairs a
cross-ring vertex event only when it is one run on each of two rings, because the links order the bisectors along a
ring and never the rings round a point. It declines the layer by name, so a valid input is not solved. Recorded under
the [reference retirement spec](./reference-retirement-decisions.md), decision 21. **Node 8 ports it.**

## Exhibit

Two draws of upstream's grid fuzz. Each is solved with the holes shown, unit weights and every other option at its
default.

Grid draw uniform-1-523:

```json
{
  "outline": [[0, 0], [0, 700], [1350, 700], [1350, 650], [1700, 650], [1700, 450], [1350, 450], [1350, 0]],
  "holes": [
    {"vertices": [[900, 300], [1150, 300], [1150, 450], [900, 450]]},
    {"vertices": [[150, 200], [550, 200], [550, 600], [150, 600]]}
  ]
}
```

Grid draw uniform-1-1977:

```json
{
  "outline": [[0, 0], [0, 1000], [1750, 1000], [1750, 900], [2000, 900], [2000, 700], [1750, 700], [1750, 0]],
  "holes": [
    {"vertices": [[1050, 500], [1550, 500], [1550, 700], [1050, 700]]},
    {"vertices": [[100, 450], [250, 450], [250, 700], [100, 700]]}
  ]
}
```

## What the pin returns

Measured on 2026-12-17 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, core's source transpiled without type
checking, under Node 24.6.0. Edge ids are the solver's. Both draws return `complete: false` with a `step-failure`, a
`simultaneous-across-rings` and `unresolved-edges`. The detail names the vertex event `[19, 22, 26]`, which "gathers
bisectors of 2 rings in other than one run on each of two".

| Draw | Interior nodes | Interior edges | Unresolved |
|---|---|---|---|
| 523 | 4 | 23 | 14 |
| 1977 | 2 | 20 | 16 |

## Correct result

Both draws solve: `complete` is true and the skeleton is sound. The true skeleton at the meeting point has not been
derived, here or in upstream's note.

**Upstream refuses these inputs by name**, so the test node 8's H16 is to port will be green on that refusal, and this
note stays open
until the event is solved (reference retirement spec, decision 18).

## Upstream's note and tests

- `docs/notes/ISSUE-skeleton-three-run-vertex-event-refused.md`.
- `packages/core/tests/straight-skeleton/holed-simultaneous-rings.test.ts`, green on the refusal of draw 523.
- `packages/core/tests/straight-skeleton/solve-skeleton-stepped.test.ts` and
  `packages/core/tests/straight-skeleton/holed-flat-and-third-front.test.ts`, which read the same draw.

## Where it is pinned

Both draws are green on their refusal, `simultaneous_across_rings`, and this note stays open (holed proof decision
18). Their step rows hold upstream's recorded bits (SSC.D532).

- `skeleton.holed.refused.holed_exhibits_grid_523`
- `skeleton.holed.refused.holed_exhibits_grid_1977`
- `skeleton.solve_steps_holed_exhibits.family.holed_exhibits_grid_523`
- `skeleton.solve_steps_holed_exhibits.family.holed_exhibits_grid_1977`
