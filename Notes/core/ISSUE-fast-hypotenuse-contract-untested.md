---
title: "The fast hypotenuse's contract assert has no test"
type: issue
area: core
status: open
date: 2026-12-21
---

# The fast hypotenuse's contract assert has no test

`compute_hypotenuse` asserts its operand contract where `NDEBUG` is off: both operands finite, the larger magnitude at
most `fast_operand_ceiling` and zero or at least `fast_operand_floor`. No test shows that the assert rejects a violation.
A wrong bound that rejects too little, or a removed assert, passes the suite.

## Why no test reaches it

A failed `assert` aborts the process. The suite has no death test, and a test seam for the predicate is not allowed
(CT.R13).

## What the tests do cover

The rows of `skeleton.numeric.hypotenuse_fast` call the function with operands inside the contract, the floor itself
included, so a bound that rejects too much aborts a Debug run.

## Correct result

A test fails when a call outside the contract is not rejected in a build where `NDEBUG` is off. The function's use waits
for node 18, under SSC.D442 (SSC.D629).
