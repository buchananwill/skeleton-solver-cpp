---
title: "Squares at the limits of the double range are misread"
type: issue
area: core
status: open
date: 2026-12-17
---

# Squares at the limits of the double range are misread

A square with finite corners near the largest doubles, or with a subnormal side, is neither solved nor refused for its
extent: it fails a step, reads as self-intersecting or collapses to a complete result of zero area. Recorded under the
[reference retirement spec](./reference-retirement-decisions.md), decision 21. **Node 6 ports it.**

## Exhibit

Three single loops, each solved with every option at its default.

Half side `4.4e307`:

```json
{"outline": [[-4.4e+307, -4.4e+307], [-4.4e+307, 4.4e+307], [4.4e+307, 4.4e+307], [4.4e+307, -4.4e+307]]}
```

Half side `1e308`:

```json
{"outline": [[-1e+308, -1e+308], [-1e+308, 1e+308], [1e+308, 1e+308], [1e+308, -1e+308]]}
```

Side `1e-310`:

```json
{"outline": [[0, 0], [0, 1e-310], [1e-310, 1e-310], [1e-310, 0]]}
```

## What the pin returns

Measured on 2026-12-17 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, core's source transpiled without type
checking, under Node 24.6.0.

| Input | `complete` | What comes back |
|---|---|---|
| Half side 4.4e307 | false | `step-failure`, "Unable to generate any collisions from graph context", with all four interior edges unresolved |
| Half side 1e308 | false | `winding-normalised` and `self-intersecting`, "decomposed into 0 sub-polygon(s) at 1 crossing point(s)"; no interior edge |
| Side 1e-310 | **true** | `vertices-canonicalised` (one of four removed) and `winding-normalised`; no interior node, three interior edges, maximum offset 0 |

For the side `1e-310` square the result's normalisation reports a degenerate extent, with both scales 1.

## Correct result

Each square **either solves, or is refused for its extent**. A complete result of zero area, a step failure and a
self-intersection are each wrong.

Two deviations in the [difference register](./difference-register.md) would refuse one of these squares without naming
its extent. Upstream's area rule, which DIFF-03 applies to the outline, fires on the side `1e-310` square. Upstream's
crossing detection, on which DIFF-02 refuses, finds a self-crossing on the half side `1e308` square.

## Upstream's note and tests

Upstream has no note and no test that solves such a square: the search was of its skeleton tests.
`packages/core/tests/straight-skeleton/normalisation.test.ts` covers the normalisation of extreme extents alone.
