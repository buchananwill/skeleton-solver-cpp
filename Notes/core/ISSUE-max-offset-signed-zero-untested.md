---
title: "No input shows that max_offset keeps -0 over a held +0"
type: issue
area: core
status: open
date: 2026-12-21
---

# No input shows that max_offset keeps -0 over a held +0

A test gap under CT.R15, not a known wrong result. [Single-loop events](./single-loop-events-decisions.md), decision 14,
keeps the `minimum` of the offered times, as upstream's `Math.min` does, so a held +0 offered -0 becomes -0. A plain
`time < held` comparison would keep +0, and no row would fail.

## Why no row builds it

`update_max_offset` is file-local in `solver/src/bisection.cpp`, so a row reaches it only through a birth. A birth's
time is `(source_offset + travel) / weight`. `travel` is the literal +0.0 where the offset rate is zero, and otherwise a
positive distance times a rate above the rounding bound, so a time of -0 needs a source offset of -0 and a product that
underflows to -0. No input of the stage rows builds both and a held +0 beside them.

## What would close it

A public or production path that offers `update_max_offset` a chosen time. A seam added for the test does not (CT.R13).
