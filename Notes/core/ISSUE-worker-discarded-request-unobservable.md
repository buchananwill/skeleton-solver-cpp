---
title: "No test shows what the solve worker discards"
type: issue
area: core
status: open
date: 2026-12-22
---

# No test shows what the solve worker discards

A test gap under CT.R15, not a known wrong result, and the one that
[exit decision 22](./interactive-demo-exit-decisions.md) names. `demo/interaction/src/solve_worker.cpp` keeps one
waiting request, which the newest overwrites, and on a stop discards the request that waits instead of solving it. A
variant that queued the requests and solved each would fail only where the queue outlasted a test's deadline, and a
variant that solved the waiting request before stopping would leave every row green.

The result box is one slot too, where the newest outcome overwrites one not yet taken
([worker decision 7](./interactive-demo-worker-decisions.md)), and nothing shows that either: a variant that queued the
outcomes and gave one to each poll passes every row.

## Why no row builds it

No public path holds the worker busy on cue, so a test cannot know that a request was still waiting when the next one
or the stop arrived, and a test cannot know that a second solve has ended without polling, which takes the first
outcome. The rows `worker.burst` and `worker.destruction_after_*` run these paths and assert what they can see:
generations that rise and end at the newest, and a destruction that returns.

## What would close it

A public path that lets a caller know or control that the worker is busy, or know that an outcome waits without taking it. A wait, hook or substitute solve added for a
test does not (CT.R13).
