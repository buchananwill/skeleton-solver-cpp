---
title: "A jittered outline completes with a malformed skeleton"
type: issue
area: core
status: open
date: 2026-12-22
---

# A jittered outline completes with a malformed skeleton

Some jittered outlines solve with `complete` true and no diagnostic, and give a skeleton that is no tree over its
walls.

## Exhibit

Nine committed corpus cases, each solved with every option at its default. The observations are of upstream's records
at `6ae0121`; edge ids are the solver's.

| Case | Observed |
|---|---|
| `sweep_offedge/offedge_plus_k7_s31676` | Edge 192 ends at its own source and is not culled; the arcs' cycle rank is 1 |
| `sweep_ladder/ladder_1x_s1`, `ladder_1x_s2` | The arcs' cycle rank is 1 |
| `sweep_ladder/ladder_1x_s5` | Walls 20 and 21 have no walk from end to end |
| `sweep_ladder/ladder_1x_s6` | Edge 77 ends at its own source and is not culled; cycle rank 1 |
| `sweep_ladder/ladder_3x_s2` | Edge 83 ends at its own source and is not culled; cycle rank 1 |
| `sweep_ladder/ladder_3x_s3`, `ladder_3x_s6`, `ladder_3x_s7` | The arcs' cycle rank is 1 |

## Correct result

Each case completes and **its skeleton is sound**: `complete` is true, no diagnostic is raised beyond the informational
ones, no interior edge that is not culled ends at its own source, the arcs form one tree that reaches every exterior
node, and each wall's two ends are joined by a walk over the interior edges that name it.

## Cause

**Not established.** The cases are grouped by what is observed, and that they share one cause, or share one with any
other note, is not established.

## Where it is pinned

Each row asserts the correct result above and is a known red. It is predicted from upstream's committed records by
the soundness rules of [node 7's decision spec](./single-loop-proof-decisions.md), decision 9; the built suite
decides.

- `skeleton.solve_sound_offedge_s31676.corpus.sweep_offedge_offedge_plus_k7_s31676`
- `skeleton.solve_sound_sweep_ladder.corpus.sweep_ladder_ladder_1x_s1`
- `skeleton.solve_sound_sweep_ladder.corpus.sweep_ladder_ladder_1x_s2`
- `skeleton.solve_sound_sweep_ladder.corpus.sweep_ladder_ladder_1x_s5`
- `skeleton.solve_sound_sweep_ladder.corpus.sweep_ladder_ladder_1x_s6`
- `skeleton.solve_sound_sweep_ladder.corpus.sweep_ladder_ladder_3x_s2`
- `skeleton.solve_sound_sweep_ladder.corpus.sweep_ladder_ladder_3x_s3`
- `skeleton.solve_sound_sweep_ladder.corpus.sweep_ladder_ladder_3x_s6`
- `skeleton.solve_sound_sweep_ladder.corpus.sweep_ladder_ladder_3x_s7`
