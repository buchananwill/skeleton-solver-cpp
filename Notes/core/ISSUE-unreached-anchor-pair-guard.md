---
title: "No test reaches the guard against two anchors within the floor"
type: issue
area: core
status: open
date: 2026-12-21
---

# No test reaches the guard against two anchors within the floor

`cluster_merges` fails with `unanchored_merge` where a merge lies outside the floor of its own anchor, or where two
anchors lie within the floor of each other ([node 7 events](./single-loop-events-decisions.md), decision 52). Rows of
`skeleton.solve_stages.coincidence.unanchored` reach the first guard. No row reaches the second.

## Why no input reaches it

An event joins the nearest anchor strictly within the floor and founds an anchor only where none is, so every anchor
is at least the floor from each anchor founded before it. The second guard and the clustering measure that distance by
the same function, `compute_anchor_distance`. A NaN distance is not within the floor, so a NaN position founds its own
anchor and fails the first guard alone.

## Reaching it

Upstream exports `assertMergesAreAnchored` so that its suite can hand it merges that the clustering cannot produce. The
port keeps the check as a file-local helper of `solver/src/coincident_events.cpp`, and a test that called it would be a
seam. A row needs the check to be part of an internal surface that production code also calls.
