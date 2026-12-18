---
title: "No public path reaches the environment check"
type: issue
area: core
status: open
date: 2026-12-18
part_of: [foundation-decisions.md]
---

# No public path reaches the environment check

The `skeleton.fp_environment` tests call the private `skeleton_solver::detail::is_fp_environment_supported` through
`solver/src/fp_environment.h`. They assert on no public surface (CT.R14), because no production code exposes the check
yet: the [foundation spec](./foundation-decisions.md), decision 11, gives it no public name.

## The gap

Nothing shows that a host is refused in an unsupported environment. A solve that omitted the check, or ignored its
answer, would leave every one of these tests green.

## Correct result

Once node 6 makes the check the first act of every solve, a test sets each changed environment, calls the public solve
and expects its refusal.
