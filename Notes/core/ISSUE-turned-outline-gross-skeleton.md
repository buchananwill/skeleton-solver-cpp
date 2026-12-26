---
title: "A turned simple outline completes cleanly with a grossly wrong skeleton"
type: issue
area: core
status: open
date: 2026-12-26
priority: high
---

# A turned simple outline completes cleanly with a grossly wrong skeleton

A simple outline with walls that are collinear and face the same way, turned and rounded, can solve with `complete` true,
no diagnostic, and a skeleton whose arcs cross and leave the shape (SSC.F176). Upstream does the same at `6ae0121`, so it
is no porting bug and the parity check cannot see it.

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

The porch with its walls on the axes, (0,0) (0,700) (700,700) (700,0) (400,0) (400,-100) (300,-100) (300,0), completes
with every node inside.

How often it happens is known from one seeded audit alone, not repeated: gross and silent on 46 of 8,000 turned float32
unions of rectangles, 12 of 4,000 turned at three decimals, and 0 of 4,000 on the axes.

## Correct result

`complete` is true with no blocking diagnostic, every node and arc lies inside the polygon, no two arcs cross and the
faces tile the polygon's area.

## The tests

None exists: the code freeze of SSC.D596 holds them, and SSC.D10 owes them when it lifts. The soundness rules of
[single-loop proof](./single-loop-proof-decisions.md) decision 9 have no containment, crossing or tiling rule, so a test
needs those rules first.

## The cure

Ruled by the user (SSC.D602): it is corrected here first, as DIFF-75 and the first work after the freeze (SSC.D601),
and upstream can adopt the finding. It does not wait for parity. It is not diagnosed. A shared cause with [the straight
bisector between collinear
walls](./ISSUE-straight-bisector-collinear-walls.md) is inferred.
