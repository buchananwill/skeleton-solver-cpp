---
title: "The origin guard silently ends sampling on a long frontage"
type: issue
area: core
status: open
date: 2026-12-17
---

# The origin guard silently ends sampling on a long frontage

The parcel slicer samples its frontage origins in a loop bounded at 512 iterations. On a longer frontage the loop ends
without a word, and everything past the last origin becomes one parcel, far wider than the maximum width. Recorded
under the [reference retirement spec](./reference-retirement-decisions.md), decision 21. It is upstream's defect:
**node 15 no longer ports `sliceStrip`**, and its slicing is an original design from the user's framing (SSC.D645).
Node 15's spec rules what becomes of this note; until then its correct result stands as a requirement on that design,
and its exhibit as a test of it.

## Exhibit

A rectangle 6,000 by 100, solved with every option at its default. `computeStrips(result, {depth: stripDepth})` gives
four strips, and `sliceStrip(strip, slice)` is called on the two whose frontage is 6,000 long, those of supporting
edges 1 and 3.

```json
{
  "outline": [[0, 0], [0, 100], [6000, 100], [6000, 0]],
  "stripDepth": 20,
  "slice": {"minArea": 0, "maxArea": 1e+30, "minWidth": 8, "maxWidth": 10, "splitIrregularity": 0, "seed": 1}
}
```

## What the pin returns

Measured on 2026-12-17 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, core's source transpiled without type
checking, under Node 24.6.0. Both long strips return the same figures.

- **511 parcels, one of them 1,392 wide.** With no irregularity the origins are 9 apart, and 512 of them reach 4,608 of
  the 6,000.
- One other parcel on each strip is 27 wide, three spacings, at a mitred end. It is a merge: the slicer merges a
  triangular parcel into its neighbour. That reading is from the source.

## Correct result

**A frontage that no merge made is no wider than `maxWidth`**, here 10. The parcels that a merge widens are not this
defect.

## Upstream's note and tests

Upstream has no note or test for this: the search was of `parcel-slicing.test.ts` for a long frontage. The source,
`packages/core/src/straight-skeleton/parcel-slicing.ts`, states that its iteration caps only bound pathological input.
