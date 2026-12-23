---
title: "A coaxial completion leaves a pair that cannot close"
type: issue
area: core
status: open
date: 2026-12-17
---

# A coaxial completion leaves a pair that cannot close

A polygon of four interior edges produces no event and no closure, and the solver completes it by pricing an exactly
coaxial pair as head-on. The step that follows cannot close the two bisectors it leaves, so a simple rectilinear
outline is not solved. Recorded under the [reference retirement spec](./reference-retirement-decisions.md), decision
21. **Node 7 ports it.**

## Exhibit

`Offset Cross Junction` of upstream's test fixtures: a single loop, solved with every option at its default, so with no
holes and unit weights.

```json
{
  "outline": [
    [8, 0], [8, 4.0001], [0, 4.0001], [0, 6.0001], [8, 6.0001], [8, 10], [10, 10], [10, 6], [18, 6], [18, 4],
    [10, 4], [10, 0]
  ]
}
```

## What the pin returns

Measured on 2026-12-17 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, core's source transpiled without type
checking, under Node 24.6.0. Edge ids are the solver's.

- `complete: false`, with 6 interior nodes and 22 interior edges.
- `coaxial-completion`: the sub-polygon `[26, 27, 28, 30]` produced no event and no closure, and was completed by
  pricing edge 28 against edge 30 as head-on.
- `step-failure`, "Unable to generate any collision from last two edges", on edges 26 and 32.
- `unresolved-edges`: edges 26 and 32.

At a perceptual floor of `1e-5` the same input returns `complete: true` with no diagnostic, 7 interior nodes and 18
interior edges.

## Correct result

The input **completes at the default options**: `complete` is true, no edge is unresolved and the skeleton is sound.

## Upstream's note and tests

Upstream has no issue note of its own for this: the search was of its `ISSUE-skeleton-*.md` notes.

- `packages/test-fixtures/src/index.ts`, `KNOWN_DEFECT_POLYGONS`, and the fixture in `rectilinear-shapes.ts`.
- `packages/core/tests/straight-skeleton/coaxial-lane.test.ts`, which pins the completion firing on this fixture at the
  default floor. That signature is evidence for this note and is not ported as an expectation.
- `docs/notes/ISSUE-skeleton-edge-accepted-before-its-face-closes.md` records that its own cure left this input failing.

## The reversed loop

The family case `roster_reversed/single_offset_cross_junction`, the same outline wound the other way, stops the same
way in upstream's record at `6ae0121`: `coaxial-completion`, `step-failure`, `unresolved-edges`, with edges 26 and 32
left without a target.

## Where it is pinned

Each row asserts the correct result above and is a known red. It is predicted from upstream's committed records by
the soundness rules of [node 7's decision spec](./single-loop-proof-decisions.md), decision 9; the built suite
decides.

- `skeleton.solve_sound_roster.corpus.single_offset_cross_junction`
- `skeleton.solve_sound_sweep_corpus.corpus.sweep_corpus_corpus_0_000001_offset_cross_junction`
- `skeleton.solve_sound_roster_reversed.family.roster_reversed_single_offset_cross_junction`
