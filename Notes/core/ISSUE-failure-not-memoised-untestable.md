---
title: "No input shows that a failed pricing is not memoised"
type: issue
area: core
status: open
date: 2026-12-21
---

# No input shows that a failed pricing is not memoised

A test gap under CT.R15, not a known wrong result. `find_or_compute_collision` in `solver/src/collision.cpp` stores a
priced answer in the memo only when the pricing returned events, and never a failure. A variant that stored the empty
list of a failure would leave every row green.

## Why no row builds it

A pricing fails only through a split, and only a primary reflex instigator splits. `find_or_compute_collision` prices a
reflex instigator without looking in or writing to the memo, so a failure is never offered to the memo in the first
place. The rule "a failure is not memoised" and the rule "a reflex instigator is never memoised" cannot be told apart
by any input: the one row that fails a pricing (a broken wavefront link on a reflex instigator) asserts an empty memo
and passes under either.

## What would close it

A pricing that fails for a bisector that is not reflex, which needs another failing step in `collide_interior_edges`,
or a public path that offers the memo a chosen result. A seam added for the test does not (CT.R13).
