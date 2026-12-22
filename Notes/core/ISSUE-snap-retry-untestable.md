---
title: "No test can tell the pair's snap retry from no retry"
type: issue
area: core
status: open
date: 2026-12-22
---

# No test can tell the pair's snap retry from no retry

Where one bisector of a pair snaps and the other does not, `snap_pair` in `solver/src/pair_snap.cpp` tries the other
again, as upstream does ([node 7 terminal cases](./single-loop-terminal-decisions.md), decision 72).

## Why no input reaches a difference

A snap writes its bisector's target and one node's in-edges. The test of another bisector's snap reads the nodes'
positions and out-edges, its own source and basis, and its parents' walls, so it reads nothing that a snap wrote. The
second attempt therefore answers as the first did.
