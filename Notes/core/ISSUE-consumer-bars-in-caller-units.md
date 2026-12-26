---
title: "Absolute bars lose rings and swallow the clip at small scale"
type: issue
area: core
status: open
date: 2026-12-17
---

# Absolute bars lose rings and swallow the clip at small scale

Offset rings and strips are computed in the caller's units against absolute tolerances. A solve that completes at any
scale then loses its offset ring when the input is small, and at a smaller scale still its strips are no longer clipped
at the requested depth. Recorded under the [reference retirement spec](./reference-retirement-decisions.md), decision
21. **Node 10 ports it.**

## Exhibit

A rectangle 83 by 37, multiplied by each factor in `scales`. Each is solved with every option at its default. With
`depth` equal to `depthFractionOfMaxOffset` times `computeMaxOffset(result)`, the calls are
`computeStrips(result, {depth})` and `computeOffsetRings(result, depth)`.

```json
{"outline": [[0, 0], [0, 37], [83, 37], [83, 0]], "scales": [1, 1e-9, 1e-10, 1e-11], "depthFractionOfMaxOffset": 0.4}
```

## What the pin returns

Measured on 2026-12-17 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, core's source transpiled without type
checking, under Node 24.6.0. Every solve is complete with no diagnostic. Shares are of the rectangle's area. The first
two rows are for comparison and are right.

| Scale | Maximum offset | Offset rings | Ring share | Strip share |
|---|---|---|---|---|
| 1 | 18.5 | 1 | 49.3% | 50.7% |
| 1e-9 | 1.85e-8 | 1 | 49.3% | 50.7% |
| 1e-10 | 1.85e-9 | 0 | 0 | 50.7% |
| 1e-11 | 1.85e-10 | 0 | 0 | 100% |

## Correct result

**The result scales with the input.** At every scale there is one offset ring holding 49.3% of the area, and the strips
hold the other 50.7%.

DIFF-17 in the [difference register](./difference-register.md) holds the change of space. It is a candidate, so until
parity node 10's port is to compute in the caller's space and reproduce this. The library has no strips or rings yet.

## Upstream's note and tests

Upstream has no note or test for this exhibit: the search was of its skeleton tests for offsets at small scale, whose
scale sweeps go no lower than `1e-6`.
