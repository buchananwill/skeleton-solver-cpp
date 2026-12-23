---
title: "No test reaches pricing's own acceptance check"
type: issue
area: core
status: open
date: 2026-12-23
---

# No test reaches pricing's own acceptance check

`price_pair` in `solver/src/collision.cpp` answers nothing where the instigator or the target is accepted. It is the
port's one form of two upstream returns: that of `collideEdges`, and that of `collideInteriorAndExteriorEdge` for an
accepted wall. A row of `skeleton.solve_stages.memo` holds the same answer from `find_or_compute_collision`, which asks
first.

## Why no input reaches it

`price_pair` is a file-local helper whose one caller, `find_or_compute_collision`, has asked the same question of the
same state and returned. Nothing between the two changes what is accepted.

## Reaching it

Upstream exports both functions, so its suite can call them. The port keeps `price_pair` file-local, and a test that
called it would be a seam. A row needs pricing without the lookup to be part of an internal surface that production code
also calls.
