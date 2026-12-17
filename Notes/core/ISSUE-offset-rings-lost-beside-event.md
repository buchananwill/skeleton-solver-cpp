---
title: "An offset a few ulps below an event loses every ring"
type: issue
area: core
status: open
date: 2026-12-17
---

# An offset a few ulps below an event loses every ring

At an offset a few ulps below an event time, the projected wavefront closes no ring. The plain ring entry then returns
an empty list, although the strips at that offset leave an area uncovered that the rings should fill. Recorded under
the [reference retirement spec](./reference-retirement-decisions.md), decision 21. **Node 10 ports it.**

## Exhibit

An outline with one hole, solved with every option at its default. For each `d` in `offsets`, the calls are
`computeOffsetRings(result, d)`, `projectOffsetWavefront(result, d)` and `computeStrips(result, {depth: d})`.

```json
{
  "outline": [[4, 6], [4, 8], [1, 8], [1, 14], [6, 14], [6, 12], [7, 12], [7, 6]],
  "holes": [{"vertices": [[5, 9], [6, 9], [6, 10], [5, 10]]}],
  "offsets": [0.999, 0.9999999999999997, 1]
}
```

## What the pin returns

Measured on 2026-12-17 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, core's source transpiled without type
checking, under Node 24.6.0. The solve is complete with no diagnostic, and the area between the outline and the hole
is 39.

| `d` | `computeOffsetRings` | Unclosed chains | Area covered by strips and rings |
|---|---|---|---|
| 0.999 | 2 rings | 0 | 39 |
| 0.9999999999999997 | **empty** | 3 | **28** |
| 1 | 2 rings | 0 | 39 |

The row at 0.999 is for comparison. `computeNodeOffsets` dates two nodes at 1.

## Correct result

**The rings tile with the strips at every offset.** At `d = 0.9999999999999997` there are two rings, and rings and
strips together cover 39.

## Upstream's note and tests

Upstream has no note or test of this input.
`packages/core/tests/straight-skeleton/offset-event-boundary-regression.test.ts` asserts that no chain is unclosed at
or beside any event of its fixtures, at distances of `1e-9` and `1e-6`, not of a few ulps.
