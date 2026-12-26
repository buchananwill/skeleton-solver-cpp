---
title: "No split shows the forward ray's travel or the incenter form's zero rate"
type: issue
area: core
status: open
date: 2026-12-21
---

# No split shows the forward ray's travel or the incenter form's zero rate

Two rules of the [single-loop events spec](./single-loop-events-decisions.md) are ported as written, and no test can
fail on either (`CT.R15`). Neither is a known wrong answer.

## Decision 36: the travel is the forward ray's

The direct strike takes its travel from the instigator against the wall's forward ray, even where only the reversed ray
reaches the line. Where the rays cross, `intersect_rays` returns the same bits for the instigator's travel against
either of them. The two differ only where the instigator is parallel to the wall within the sine bar, and there no
segment validates, as both end rays run along the wall. The row
`skeleton.solve_stages.splits.kind.only_the_reversed_ray_reaches_keeps_the_forward_kind` sees the kind alone.

## Decision 33: the incenter form's `-cross(d, e)`

The incenter form's rate towards the wall enters its divisor alone, where the sign of an exact zero vanishes into the
other term, or the divisor is zero and refused. The direct strike's `cross(-d, e)` reaches its distance, which
`skeleton.solve_stages.splits.direct_strike.keeps_the_positive_zero_rate_signed_zero` pins.

## Correct result

A test that fails where either rule is broken, or a ruling that the rule needs none. **Ruled, SSC.D629: it needs none.**
The note is deleted with the two test comments that cite it, when the code freeze lifts.
