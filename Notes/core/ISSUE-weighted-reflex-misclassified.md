---
title: "Reflexness read from the weighted direction misclassifies a convex corner"
type: issue
area: core
status: open
date: 2026-12-19
---

# Reflexness read from the weighted direction misclassifies a convex corner

`is_reflex` decides a bisector's reflexness from the dot of its clockwise parent's basis and its own basis, which at
non-unit weights is the weighted velocity and no longer points along the corner's geometric bisector. At a convex
corner whose walls differ enough in weight, that dot is negative and the corner is classed as reflex. Upstream has the
same defect and node 7 reproduced it under [events decision 12](./single-loop-events-decisions.md); it is one of the two
mechanisms [weighted splits missed](./ISSUE-weighted-split-missed.md) names. **Node 7 ports it.**

## Exhibit

The weighted test boundary of the C++ tests: a square whose walls at node 0 have weights 1 and 0.2. The bisector born at
node 0, clockwise parent wall 0 and widdershins parent wall 3, has the weighted basis (1, -0.5). Wall 0's basis is
(0, 1), so the dot is -0.5.

## What the pin returns

`is_reflex` is true for that bisector. The corner of a square is convex.

## Correct result

`is_reflex` is false at a convex corner whatever the weights, and true at a reflex corner whatever the weights.

## Test

`skeleton.solve_stages.state.is_reflex.weighted_defect` asserts the correct result and is red. That upstream's value is
reproduced is proved by the recorded oracle vectors, not by a green row.
