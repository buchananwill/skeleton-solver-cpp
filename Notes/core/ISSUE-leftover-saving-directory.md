---
title: "A leftover .saving directory blocks saving its path"
type: issue
area: core
status: open
date: 2026-12-21
part_of: [interactive-demo-decisions.md]
---

# A leftover .saving directory blocks saving its path

The interactive demo saves by staging the text in a directory it makes at `<path>.saving` and renaming the file in it
over the path ([interactive demo](./interactive-demo-decisions.md), decision 30; SSC.D343). Two gaps remain.

## A directory a crash leaves behind

A process that ends between making the directory and removing it leaves it there. Every later save of that path is then
refused with `<path>: not written, <path>.saving cannot be made`, until a person removes the directory.

To reproduce, make an empty directory named `new.case.saving` and save to `new.case` beside it.

**Correct result:** a save is not blocked by what an earlier, ended save left. Saving also never writes over what it did
not make, so the fix must tell the two apart, which needs a design decision.

## The staged-write refusal has no test

`write_solve_input` refuses with `not written, the text cannot be staged` when the directory is made and the file in it
cannot be written. No row reaches that refusal: nothing a test can set up through the public surface makes a directory
that the call itself creates refuse a write (CT.R15 name-fidelity-gap). The `input_saving` rows cover the refusal to
make the directory and the failed rename.
