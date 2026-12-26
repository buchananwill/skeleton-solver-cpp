---
title: "Extreme scale gives an infinite magnitude, a blind causality check and wrong offsets"
type: issue
area: core
status: open
date: 2026-12-26
priority: high
---

# Extreme scale gives an infinite magnitude, a blind causality check and wrong offsets

The solve accepts extents to 2^1022 (DIFF-68) and works in unit space. The causality check and upstream's offset layer
work in the caller's space, where their products overflow and underflow well inside that range (SSC.F173). Both follow
upstream.

## Exhibit and what is returned

Measured on 2026-12-26: the solves by this library's linux_gcc build at e34e6f7, the offsets by upstream's source at
`6ae0121` on Node 22.24, as node 10 has not ported them.

| Input | Scale | Returned | Correct |
|---|---|---|---|
| The porch of SSC.F176 | 2^1010 | complete, a node at infinity and three magnitudes of NaN (SSC.F196) | finite values |
| The house (0,0) (0,2) (1,3) (2,2) (2,0) | 1e154 | complete, causality violation of magnitude infinity | no violation, as at 1 |
| The rosette of [far translation](./ISSUE-far-translation-causality.md) | 2^600, 2^-600 | complete, no diagnostic | the violation reported at 1 |
| A rectangle, 83 by 37, largest offset over the scale | 2^512 | infinity | 18.5 |
| The same | 2^-540 | 19.027027027027028 | 18.5 |
| The same | 2^-700 | 0 | 18.5 |

The rosette is the note's second exhibit at its first translation, with every coordinate then multiplied by the scale.
The rectangle is right at 1, 2^500 and 2^-500. Its solves are all complete.

## Correct result

A longest side outside 2^-256 to 2^256 is refused as `extent_out_of_range` (SSC.D613), which every exhibit above is.
Inside it a diagnostic, its presence included, and an offset over the scale are the same at every scale that is a power
of two, and no public double is NaN or infinite (scope 47, SSC.D258). Both held over the single loops that SSC.F197
measured, the offsets on the rectangle alone.

## The tests

None exists: the code freeze of SSC.D596 holds them, and SSC.D10 owes them when it lifts.

## The cure

Ruled, SSC.D613 and SSC.D615, and unbuilt: the solve refuses outside the limit, Geometry refuses a graph outside it, the
causality check follows upstream, and node 12 adopts DIFF-17's move to unit space.
