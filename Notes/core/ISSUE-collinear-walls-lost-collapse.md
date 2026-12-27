---
title: "A collapse between nearly collinear walls is lost and the wrong skeleton completes cleanly"
type: issue
area: core
status: open
date: 2026-12-26
priority: high
---

# A collapse between nearly collinear walls is lost and the wrong skeleton completes cleanly

Where two walls face the same way and are collinear to within the perceptual floor, the solve can treat them as one wall
at one step and as two at the next. It then has `complete` true, no diagnostic and a skeleton that is provably wrong:
its arcs may cross and leave the shape (SSC.F176) or may all lie inside it (SSC.F184). Upstream does the same at
`6ae0121`, so it is no porting bug and the parity check cannot see it.

**More than one reading of correct exists here, these two first** (SSC.F184). Read as collinear within the floor, the
porch has a node at depth 250 above it. Read exactly, its ridge leaves for a node at depth 150, to the side the step's
sign chooses, however small the step. The user ruled the collinear reading, as "I think I agree" (SSC.D603), which the
correction's spec confirms in detail: within the floor it changes results that are exactly right today, and beyond it it
says nothing (SSC.F185, SSC.F186). A result that is neither is not thereby wrong: there are more valid readings than
these two (SSC.F186).

## Exhibit

Both are simple loops, solved with every option at its default.

A square with a porch, turned about a degree, to three decimals:

```json
[[-631.697,-359.164],[-645.23,-1059.033],[-845.192,-1055.167],[-847.126,-1155.148],
 [-947.107,-1153.215],[-945.174,-1053.233],[-1345.099,-1045.501],[-1331.566,-345.631]]
```

A turned outline in float32 coordinates:

```json
[[-1139.162109375,1017.3425903320312],[-1391.17626953125,153.3467559814453],
 [-1967.173583984375,321.3562316894531],[-1911.17041015625,513.3552856445312],
 [-2199.1689453125,597.3600463867188],[-2171.16748046875,693.3595581054688],
 [-1883.1688232421875,609.3548583984375],[-1715.1593017578125,1185.35205078125]]
```

## What is returned

Measured on 2026-12-26, by this library's linux_gcc build at e34e6f7 and by upstream's source on Node 22.24.

| Exhibit | `complete` | Diagnostics | Interior nodes outside the polygon |
|---|---|---|---|
| The porch | true | none | 1 of 4, at (-20832.668, 19924.448) |
| The float32 outline | true | none | 1 of 5, at (-1847.184, -338.646) |

The same porch on the axes, (700,700) (700,-e) (500,-e) (500,-100) (400,-100) (400,0) (0,0) (0,700), by its step `e`:

| `e` in unit space | Depths of the interior nodes | |
|---|---|---|
| to 1e-8 | 50, 70.7, 250, 350 | the collinear reading |
| 1e-8 to 2e-8 | 50, 70.7, 350 | proved wrong, and silent |
| above 2e-8 | 50, 70.7, 150, 150, 350 | the exact reading |

The band is that of [the window and the box](./ISSUE-window-box-gap-band.md).

How often: of 4,000 seeded porches turned and kept to three decimals, 186 are proved silent failures from the input and
the graph alone, 24 of them with a node outside (SSC.F186). A result that merely matches neither reading is not thereby
wrong: 371 such results are exact skeletons of inputs within the rounding.

## Why

From the user's step-through (SSC.F182), confirmed and located in SSC.F183, on the first exhibit's ids, by the collinear
reading. Before them, step 2 merges two events 9.6e-7 apart as one point at the floor, so e17 is born off its walls'
locus, and the next test allows 1e-8 (SSC.F184).

1. **The true event is discarded.** e9 and e17 meet at t = 250. `collideInteriorEdges` types the pair
   `phantomDivergentOffset`, as the two time readings, one from each of the collinear walls, differ by 9.6e-7 against
   `HELD_SIMULTANEITY_WINDOW`, 1e-8.
2. **A collapsed region bears an edge.** Wall e1's live segment has negative length from t = 250 and nothing asks.
   `addBisectionEdge` reads the parents alone, so e18 is born at the centre, at t = 350, pointing back along e15.
3. **The triangle closes anywhere.** `solveTerminalPoint` guards only its division, so it accepts a point at 29 times
   the edges' `maxOffset` and 20,339 units off e17's ray.

## Correct result

`complete` is true with no blocking diagnostic and the skeleton is that of the collinear reading (SSC.D603), to within
the input's rounding. For the porch, the collinear reading has a node at depth 250 where e9 meets e17, and the exact one
has nodes at depths 50, 50, 150 and 350, the one at 150 at (-792.302, -906.161). Every node and arc lies inside the
polygon, no two arcs cross and the faces tile it. Containment and crossing alone do not show it: the porches in the band
pass both, and fail the rule that an arc between two walls of one direction is square to them (SSC.F186).

## The tests

None exists: the code freeze of SSC.D596 holds them, and SSC.D10 owes them when it lifts. The soundness rules of
[single-loop proof](./single-loop-proof-decisions.md) decision 9 have no containment, crossing or tiling rule, so a test
needs an expected skeleton, or those rules and one that fails on the porches in the band. By the user's requirement
(SSC.F182) the tests and the fix answer at least the first two causes above, each by a test that fails without it: the
event the ruled reading requires is taken, and a collapsed segment can bear no edge and cannot end `complete`.

## The cure

Ruled by the user (SSC.D602): it is corrected here first, as DIFF-75 and the first work after the freeze (SSC.D601), and
upstream can adopt the finding. It does not wait for parity. Its cause is above and its design is not. Two one-line
cures were tried and neither serves (SSC.F183). A shared cause with [the straight bisector between collinear
walls](./ISSUE-straight-bisector-collinear-walls.md) is inferred.
