---
name: cpp-testing
description: >
  Test policy for this C++ straight-skeleton solver, a differential port of a TypeScript solver: test levels, the
  oracle and its fixtures, tolerances, geometric invariants, known defects and production test seams. Use whenever you
  write, modify, plan or review a test, a fixture or a comparison against the TypeScript solver, or are tempted to add
  a test-only accessor to production code. Every rule carries a citable serial (CT.R<n>).
---

# C++ Testing

Until the parity milestone (roadmap node 12) the TypeScript solver is the source of logic and the oracle. After it this
library leads, and the oracle is its reviewed goldens. A test shows two separate things: that the result agrees with the
oracle, and that the answer is valid geometry. Neither substitutes for the other.

Each rule is cited as `CT.R<n> <label>`; `python Scripts/journal.py show CT.R<n> --why` prints a rule with its reasons,
which are at the end of this file. General coverage and can-it-fail rules are `spec-fidelity`'s. The test framework,
its commands and the oracle's location come from the project's [CLAUDE.md](../../../CLAUDE.md).
Layout and what [`Scripts/lint_samples.py`](../../../Scripts/lint_samples.py) lists belong to
`python Scripts/dev.py check`; the rules' texts stay for writers.

## Levels and form

- **[CT.R1 lowest-level-first]** Test each production path at the lowest level that exercises it: a pure function, then
  a stateful type or solver stage, then a whole solve.
- **[CT.R2 no-mirrored-glue]** Never drop a level by reimplementing production glue inside the test.
- **[CT.R3 cases-as-row-table]** Write tests that differ only in their data as one test over a table, with each row
  reported by name.

## The oracle

- **[CT.R4 oracle-produces-expectations]** Until the parity milestone, take differential expectations from a run of the
  TypeScript solver, never from the C++ port's own output and never by editing a recorded result.
  - From the milestone, change a golden only under a recorded decision naming the change of output, after the invariants
    pass on the new result and it has been reviewed. Never re-record one just to make a test pass.
- **[CT.R5 fixture-records-provenance]** Record with each fixture the oracle's revision, the exact input and options,
  and how to regenerate it, with numbers written so that they round-trip.
- **[CT.R6 compare-like-with-like]** Compare topology, counts, order and outcome exactly, and coordinates exactly or
  within a named tolerance that states its reason.
  - Canonicalise only an order the solver's contract leaves unspecified.
- **[CT.R7 no-widening-to-pass]** Never widen a tolerance, loosen a comparison or drop a case to make a test pass.

## Invariants

- **[CT.R8 invariants-beside-oracle]** Assert the geometric invariants on every successful solve a test makes,
  independently of agreement with the oracle.
  - Assert those the spec names, such as finite coordinates, valid indices, consistent adjacency, and faces that
    cover the input's area without overlap.
- **[CT.R9 determinism-is-tested]** Test that identical input gives bit-identical output across repeated solves in one
  build.
- **[CT.R10 hostile-input-cases]** Test degenerate, near-degenerate, non-finite and extreme input, and the outcome
  reported when a bound is exhausted.

## Defects

- **[CT.R11 never-green-on-defect]** A test is never green because it asserts a defect: never record wrong output as
  the expectation, whether the port or the oracle produced it.
  - A known defect's test asserts the correct result, or the invariant the defect violates, and stays failing until
    the cure. Its issue note and the known-red list both name it.
  - Never hide or invert a known red: no expected-failure marker (CTest `WILL_FAIL`, `should_fail` and the like), no
    skip, no disabling, no exclusion from the default run, and no pinned defect signature.
  - A defect that production code refuses by name has a test that is green on the refusal.
- **[CT.R12 escalate-oracle-defects]** Report a defect found in the oracle to the lead with its reproducing input;
  never repair it silently.
  - From the parity milestone it may be cured here, under the decision that changes its golden.

## Production code

- **[CT.R13 no-test-seam]** Add no test seam to a production file, meaning any file outside the test directories.
  - A test seam is any of these:
    - a function, member or macro named `for_testing`, `test_seam`, `test_only`, `test_hook` or an equivalent;
    - a function whose only purpose is to be called from tests;
    - a `friend` declaration that exists to expose private state to tests;
    - a public accessor whose comment names the test that needs it rather than a production caller;
    - a conditional-compilation block that exists only for tests.
- **[CT.R14 assert-public-surface]** Assert on what production code exposes publicly.
- **[CT.R15 name-fidelity-gap]** When no public path can demonstrate a behaviour, file the gap as an issue note, and
  name it in a one-line comment at the weaker assertion.

## Reasons

### [CT.R8 invariants-beside-oracle]

Agreement proves only that two programs do the same thing. An invariant catches the defect they share, and it still
holds where a tolerance has to allow the coordinates to differ.

### [CT.R11 never-green-on-defect]

This is the upstream solver's own rule. A green test that pins wrong output turns the defect into a contract: whoever
fixes it breaks the suite, and whoever reads the suite believes the behaviour is intended. An absent test hides the
defect instead. The user ruled that this library keeps its known defects failing: it is small enough to be engineered
to a higher standard than a port buried in a large host project, where a red test is noise.

### [CT.R12 escalate-oracle-defects]

A silent repair makes every later divergence ambiguous between a porting error and an intended change.

### [CT.R13 no-test-seam]

A production file describes what the library does, not how it is exercised. Most needs to see a private field dissolve
once the test observes the behaviour the code commits to publicly. The fix for a seam is to remove it and rewrite the
test against that surface.
