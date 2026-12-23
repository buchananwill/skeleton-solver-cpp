---
title: "A translated near-regular shape completes with a malformed skeleton"
type: issue
area: core
status: open
date: 2026-12-22
---

# A translated near-regular shape completes with a malformed skeleton

Some translations of the near-regular circle of 48 and rosette of 40 solve with `complete` true and no diagnostic,
and give a skeleton that is no tree over its walls. It is filed apart from the
[far translation](./ISSUE-far-translation-causality.md) rows, whose symptom is a causality violation that the solve
reports.

## Exhibit

The committed corpus cases `sweep_fine/fine_<shape>_<t>`, each solved with every option at its default, where every `x`
and `y` of the shape has `t` added to it. The observations are of upstream's records at `6ae0121`.

| Shape | `t` | Observed |
|---|---|---|
| Circle 48 | 2e9 | Interior edges 101 and 102 end at their own source and are not culled; the arcs' cycle rank is 1 |
| Circle 48 | 4e10, 5e10, 6e10 | The arcs' cycle rank is 1, and walls 27 and 30 have no walk from end to end |
| Circle 48 | 3e11, 4e11, 5e11 | An unculled edge ends at its own source (118); the arcs' cycle rank is 1 |
| Rosette 40 | 7e10, 8e10, 9e10, 1e11 | Edges 83 and 84 end at their own source and are not culled; cycle rank 2 |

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

- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_2000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_40000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_50000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_60000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_300000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_400000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_500000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_70000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_80000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_90000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_100000000000`
