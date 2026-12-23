---
title: "Collinear samples with canonicalisation off give a solve that runs backwards"
type: issue
area: core
status: open
date: 2026-12-17
---

# Collinear samples with canonicalisation off give a solve that runs backwards

With canonicalisation turned off, vertices sampled along an outline's edges can give a solve that reports complete
while a bisector runs backwards in time. The default options remove the samples and solve the bare shape. Recorded
under the [reference retirement spec](./reference-retirement-decisions.md), decision 21. **Node 7 ports it.**

## Exhibit

Upstream's reflex L, clockwise, cut into 6 pieces per edge with every inserted sample displaced by up to `1e-3` along
its own edge only:
`jitteredSamples(clockwise(JITTER_REFLEX_L), 6, 23757, 1e-3, false)`, from upstream's `jitter-helpers.ts`. A single
loop of 36 vertices, solved with `noiseFloor: 0` and every other option at its default.

```json
{
  "outline": [
    [100, 100], [100, 149.99988630196825], [100, 199.99986791947205], [100, 250.00024592631868],
    [100, 299.9999810035294], [100, 349.99910640531033], [100, 400], [125.00091390647087, 400],
    [150.00081250985153, 400], [174.99972734540236, 400], [199.9993847081773, 400], [225.00069832313525, 400],
    [250, 400], [250, 374.9996433097366], [250, 350.0007632458368], [250, 325.0009398421347],
    [250, 300.00061001873667], [250, 275.0007368698176], [250, 250], [274.9990914327232, 250],
    [300.000568015147, 250], [324.9998096701922, 250], [349.9994756963383, 250], [374.99975407715795, 250],
    [400, 250], [400, 225.00047811447828], [400, 199.9997065619519], [400, 174.9996080091875],
    [400, 150.00025634204317], [400, 124.99957924953476], [400, 100], [350.00081912700364, 100],
    [300.0006171177123, 100], [250.00056379872655, 100], [199.99901900132, 100], [149.99907161550877, 100]
  ],
  "noiseFloor": 0
}
```

The bare shape is `[100, 100] [100, 400] [250, 400] [250, 250] [400, 250] [400, 100]`.

## What the pin returns

Measured on 2026-12-17 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, core's source transpiled without type
checking, under Node 24.6.0. Edge and node ids are the solver's; distances are in unit space.

- **`complete: true`**, with 32 interior nodes and 67 interior edges.
- `causality-violation`, direction oracle: interior edge 102, from node 65 to node 67, ends 0.29 behind its own source
  along its basis.
- Neither upstream's area rule nor its contact rule fires on the outline, so the rule DIFF-03 adds does not refuse it.

At the default options the bare shape returns `complete: true` with no diagnostic, 3 interior nodes and 10 interior
edges, and the 36 vertices return the same skeleton after canonicalisation removes 30 of them.

## Correct result

With `noiseFloor: 0` the input completes with **no causality violation**, and its skeleton is the bare shape's, plus one
arc for each inserted sample between the two collinear walls the sample splits. Upstream derives the bare shape's arcs
by hand:

| From | To |
|---|---|
| (100, 100) | (175, 175) |
| (250, 250) | (175, 175) |
| (175, 175) | (175, 325) |
| (175, 175) | (325, 175) |
| (100, 400) | (175, 325) |
| (250, 400) | (175, 325) |
| (400, 100) | (325, 175) |
| (400, 250) | (325, 175) |

## Upstream's note and tests

- `docs/notes/solver-hardening-backlog.md`, item 2.
- `packages/core/tests/straight-skeleton/along-edge-jitter.test.ts`, whose header records that cells of this family are
  wrong with the stage off. Its sampled cells do not include this one.
- `packages/core/tests/straight-skeleton/jitter-helpers.ts`, the construction and the hand-derived skeleton.

## Where it is pinned

Each row asserts the correct result above and is a known red. It is predicted from upstream's committed records by
the soundness rules of [node 7's decision spec](./single-loop-proof-decisions.md), decision 9; the built suite
decides.

- `skeleton.solve_sound_roster.family.exhibits_collinear_samples`
