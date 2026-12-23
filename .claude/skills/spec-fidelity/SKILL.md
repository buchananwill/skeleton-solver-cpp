---
name: spec-fidelity
description: >
  Language-agnostic correctness rules for implementing a specification: complete and literal specification
  compliance, behaviour fidelity, the permitted adaptation of a spec's code samples, the anti-paraphrase rule, logic
  correctness at boundaries and conditions, and test coverage of every new logic path. Loaded by name by planners,
  implementers and reviewers; every rule carries a citable serial (SF.R<n>).
---

# Spec Fidelity

The spec, plan or task fixes a behaviour contract: the inputs the code accepts, the outputs it returns, the invariants
it maintains, the side effects it performs and the edge cases it handles. These rules hold the implementation to that
contract and to the plain correctness every contract assumes. Each is cited as `SF.R<n> <label>`;
`python Scripts/journal.py show SF.R<n> --why` prints a rule with its reasons, which are at the end of this file.

## Specification compliance

- **[SF.R1 satisfy-every-requirement]** Satisfy every requirement of the spec completely, never in part.
- **[SF.R2 nothing-unrequested]** Add no behaviour the spec did not ask for.
- **[SF.R3 exact-specified-behaviour]** Produce exactly the specified behaviour: every edge case handled, every side
  effect performed, every invariant held, and no output the spec does not describe.

## Code samples

- **[SF.R4 samples-adapt-surface-only]** Adapt a spec's code sample only in its surface, never in what the code can
  compute, return or affect.
  - Permitted: a parameter name, a helper structure or an idiom changed to satisfy a standing style or best-practice
    rule, with the behaviour unchanged.
- **[SF.R5 declare-sample-adaptations]** State each adaptation with the rule it satisfies and the evidence that the
  behaviour is unchanged.

## Anti-paraphrase

- **[SF.R6 no-paraphrased-behaviour]** Never recast specified behaviour as aspiration or a looser invariant.
  - Exception: a declared sample adaptation under `SF.R5 declare-sample-adaptations` whose behaviour is verifiably
    preserved.
- **[SF.R7 escalate-undeliverable-behaviour]** Escalate undeliverable behaviour; never weaken it silently.

## Logic correctness

- **[SF.R8 no-off-by-one]** Make index, slice, range and pagination arithmetic correct at both ends.
- **[SF.R9 handle-boundary-inputs]** Handle every boundary input: empty, a single element, zero, the maximum, and the
  first and last.
- **[SF.R10 correct-conditions]** Make every condition and comparison operator test what is meant.
- **[SF.R11 rely-only-on-contracts]** Rely only on what a called function's contract guarantees about its arguments
  and return value.
- **[SF.R12 validate-at-boundaries]** Check every value entering at a system boundary for null and validity before
  use.
- **[SF.R13 no-silent-absence]** Never let a short-circuit or optional access turn a required value into a silent
  absence.
- **[SF.R14 exhaustive-closed-sets]** Handle every member of a closed set in a branch or lookup over it, so a new member
  cannot fall through silently.
- **[SF.R20 implementations-agree]** Where one rule is implemented twice (client and server validation, a client
  preview and a server commit, a TypeScript and a SQL ordering), make the two agree on a traced real input.

## Test coverage

- **[SF.R15 test-every-logic-path]** Give every new logic path a test.
- **[SF.R16 test-edge-cases]** Exercise the edge cases: empty input, ties, maximum values, boundaries and the error or
  refusal path.
- **[SF.R17 tests-can-fail]** Assert against an independent expectation, never against the implementation's own
  derivation.
- **[SF.R18 no-focused-skipped-tests]** Leave no focused, skipped or placeholder test in the suite.
- **[SF.R19 ordering-tests-misorder-inputs]** Supply an ordering test's inputs in the wrong order.

## Reasons

### [SF.R1 satisfy-every-requirement]

A requirement addressed in part reads as done and is not. Walk every requirement of the spec, its edge cases
included, and confirm each is met in full.

### [SF.R2 nothing-unrequested]

Unrequested behaviour is unreviewed against any contract, and the next reader cannot tell it from a requirement.
Propose it to the spec's owner instead.

### [SF.R3 exact-specified-behaviour]

The contract is non-negotiable. A function that omits an edge case, returns a value the spec does not describe, or
skips a side effect is wrong regardless of how clean the code reads.

### [SF.R4 samples-adapt-surface-only]

A spec's declarations (types, signatures, table and column definitions) are its contract, and the implementer matches
their shape; see `SF.R7 escalate-undeliverable-behaviour`. Only the surface of a declaration may be adapted, and only
where it conflicts with a standing rule, as `SF.R4` permits. Illustrative snippets, such as a sketch of how a call site
might look, are best-effort guidance and are adapted freely. The test is behaviour: if the surface differs and the
behaviour is identical, the adaptation is faithful. A missing edge case, an extra side effect, a
relaxed invariant, or a parameter added or removed in a way that changes what the function can express is a
deviation.

### [SF.R5 declare-sample-adaptations]

A declared adaptation reads: "Adapted the sample signature to satisfy <named rule>; behaviour unchanged: <evidence>".
Naming the rule separates a principled adaptation from a paraphrase, and the evidence is what a reviewer checks
against the diff.

### [SF.R6 no-paraphrased-behaviour]

Watch for these framings in code, comments, reports and debriefs:

- "The spec says X but **in practice we need** Y."
- "The spec's X is **shorthand** for Y."
- "The **critical invariant** the spec requires **is preserved**..." (when the invariant has been weakened)
- "Captured in the closure **rather than passed per-row**..." (when the change affects what the behaviour can express)
- "The spec's **intent** is..." / "What the spec actually means..."
- "**Effectively equivalent** to..." / "**Functionally the same** as..."
- "The real requirement is..."

When such a phrase argues that the behaviour has been replaced with a looser invariant, the paraphrase is not a valid
framing, however internally consistent the alternative invariant sounds. Restore the literal behaviour, or escalate it
under `SF.R7 escalate-undeliverable-behaviour`.

### [SF.R7 escalate-undeliverable-behaviour]

A spec that is impossible, contradictory or underspecified goes back to its owner. A deviation from a spec-declared
type, interface or signature is resolved only by restoring the literal shape or by escalating; a comment, commit
message or debrief documenting it, a rename that leaves its shape, or deferral to a later phase does not resolve it.

### [SF.R8 no-off-by-one]

Off-by-one errors cluster where two arrays are kept aligned by index, in slicing, and in pagination bounds.

### [SF.R10 correct-conditions]

The common forms are an inverted condition, a wrong comparison operator, a loose equality where a strict one is meant
(`==` against `===`), and a loop condition that stops one step early or late.

### [SF.R13 no-silent-absence]

Optional chaining, a defaulting lookup or a short-circuit `&&` can turn a value that must exist into `undefined`, null
or a default, and the failure surfaces far from its cause. Where the value is required, its absence is an error at the
point of access.

### [SF.R14 exhaustive-closed-sets]

A `switch` or lookup over a union or enum with a default branch absorbs a member added later. Make the missing case a
compile-time or loud runtime failure.

### [SF.R15 test-every-logic-path]

Name the untested scenario, not "needs more tests": the input, the path it takes and the outcome it should produce.

### [SF.R17 tests-can-fail]

A test that cannot fail proves nothing. The common forms: an assertion that recomputes the expected value the way the
implementation does; a mock that returns exactly what the assertion checks; a snapshot of the output being changed.

### [SF.R19 ordering-tests-misorder-inputs]

A test of sorting, priority or sequencing whose inputs already arrive in the expected order passes by accident.

### [SF.R20 implementations-agree]

Two implementations of one rule fail silently by construction: each passes its own tests, and the disagreement shows
only when one side's output meets the other's. Reasoning that they agree is not evidence; tracing one concrete input
through both is. Text ordering is the common case: a database `ORDER BY lower(x)`, a collation and a client
`localeCompare` disagree on accents, case and some scripts.
