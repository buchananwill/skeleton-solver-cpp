---
name: low-entropy-design
description: >
  Language-agnostic design principles for low-entropy code: the five entropy axes (description length, change blast
  radius, configuration space, path count, abstraction layering), deviation and consolidation, code that looks wrong,
  comments as entropy, duplicated knowledge, responsibility groups, mechanical decomposition, nesting depth and
  abstraction layering. Loaded by name by planners, implementers and reviewers; every rule carries a citable serial
  (LE.R<n>).
---

# Low-Entropy Design

Entropy is the number of ways code could differ while still doing what it does: every choice a reader must discover by
reading, because the rules did not let them predict it. The behavioural contract fixes what the system must do; that is
essential complexity. Everything else is accidental, and each accidental degree of freedom is a place for a bug to
hide, a thing an engineer must reason about, and a cost paid on every future change. Every rule below lowers entropy on
at least one axis without changing the contract. Each is cited as `LE.R<n> <label>`;
`python Scripts/journal.py show LE.R<n> --why` prints a rule with its reasons, which are at the end of this file.

The language-specific applications live in the project's style skill for that language, `<language>-style`.

## The five axes

- **[LE.R1 minimal-description-length]** Express the contract in the least code and the fewest distinct concepts.
- **[LE.R2 minimal-blast-radius]** Keep what one change must read, edit or recompile as small as possible.
- **[LE.R3 one-form-per-concept]** Admit one acceptable form for each concept.
- **[LE.R4 minimal-path-count]** Keep the execution paths and nested states a reader must hold at once to a minimum.
- **[LE.R5 one-abstraction-level]** Keep each unit at one level of abstraction, calling down into the level beneath.

## Bounds on every change

- **[LE.R6 deviation-must-cost-effort]** Write the house form; a deviation takes a deliberate, explicit form that
  carries its own justification, such as an explicit specifier, a one-line why or a named exception.
  - Where the house style bans the cheap form of something, the explicit form is the only alternative.
- **[LE.R7 count-whole-system]** Consolidate only when the result is simpler to describe than what it replaces.
  Count every flag, parameter, template and concept the consolidation adds.
- **[LE.R8 lean-towards-consolidation]** Consolidate a near-duplicate into one named unit.
  - Exception: a consolidation that fails `LE.R7 count-whole-system`.
- **[LE.R9 preserve-behavioural-contract]** Never change behaviour while lowering entropy.
  A change that needs a behaviour change is a separate, specified change.
- **[LE.R10 code-reads-as-correct]** Make correct code read as correct: a counter-intuitive contract assumption, an
  invariant established elsewhere or an ordering dependency is made visible where it is relied on.

## Comments are entropy

A comment has no functional outcome: no compiler reads it, no test checks it, and nothing forces it to change when the
code does. A comment that restates the code is duplicated knowledge in which one copy is unverified.

- **[LE.R11 comment-states-only-intent]** Write a comment only for intent the code cannot express: why this approach,
  what constraint forced it, or what contract an API promises, at the minimum length a new reader needs.
- **[LE.R12 correct-not-annotate]** Correct a design flaw in the code's shape, never in a comment that defends it.

## Description length

- **[LE.R13 merge-semantic-inversions]** Merge functions whose bodies differ only in a scalar, sign, direction or enum
  value into one parameterised function.
- **[LE.R14 share-overload-bodies]** Give overloads that differ only in qualification one shared implementation.
- **[LE.R15 use-library-algorithm]** Replace a hand-rolled loop that replicates a library algorithm with the library
  call.
- **[LE.R16 no-dead-code]** Delete unreachable code and unused declarations.

## Change blast radius

- **[LE.R17 split-by-change-reason]** Give each responsibility group its own file; groups that change for different
  reasons live apart.
  - Exception: a split that would separate owned state from the code that manages its lifetime, which the language's
    own decomposition rules weigh.
- **[LE.R18 mechanical-decomposition]** Keep a decomposition purely mechanical: extract, move and adjust includes,
  with no redesign, optimisation or change of logic.
- **[LE.R19 follow-split-conventions]** Follow the codebase's existing convention for splitting files.
- **[LE.R20 no-rename-during-move]** Rename nothing during a structural move; renames are a separate pass.
- **[LE.R21 include-only-what-used]** After a decomposition, have each file include only what it directly uses.

## Configuration space

- **[LE.R22 match-established-form]** Write a concept the codebase already has in the codebase's established form for
  it.
  - Exception: a divergence made explicit under `LE.R6 deviation-must-cost-effort`.

## Path count

- **[LE.R23 max-nesting-depth]** Nest no function deeper than three levels: function scope, an outer and an inner
  block.
- **[LE.R24 supply-missing-abstraction]** Remove nesting that resists decomposition by introducing the abstraction the
  design lacks, not by extracting incoherent helpers.

## Abstraction layering

- **[LE.R25 no-low-in-high]** Extract low-level work inside a high-level function into a named function or type at
  the level beneath.
- **[LE.R26 hot-loops-stay-plain]** Do no high-level work per element of a tight low-level loop: no indirect or virtual
  call, allocation, keyed lookup or dynamic cast.

## The canon

These texts are the foundation of the principle; frame a design argument by their ideas by name.

- **Brooks, _No Silver Bullet_**: essential vs. accidental complexity.
- **Hunt & Thomas, _The Pragmatic Programmer_**: software entropy, broken windows, DRY as single representation of
  knowledge.
- **Lehman's laws of software evolution**: complexity grows unless work is done to reduce it.
- **Fowler, _Refactoring_**: behaviour-preserving transformation.
- **Ousterhout, _A Philosophy of Software Design_**: change amplification, cognitive load, unknown unknowns; deep
  modules.
- **Parnas, _On the Criteria to Be Used in Decomposing Systems into Modules_**: modules hide decisions likely to
  change.
- **Martin, Common Closure and Single Responsibility Principles**: things that change together belong together.
- **Lakos, _Large-Scale C++ Software Design_**: physical design, compile-time coupling, levelization.
- **Page-Jones, connascence**: graded strength and locality of coupling.
- **McCabe, cyclomatic complexity**: independent path count.
- **Beck, _Smalltalk Best Practice Patterns_, "Composed Method"**: every operation in a method at one level of
  abstraction.
- **Dijkstra, the THE multiprogramming system**: layered design; each layer uses only the one beneath it.
- **Acton, data-oriented design**: hot loops operate on plain contiguous data, not on objects and indirection.
- **Signalling theory (Spence; Zahavi's handicap principle)**: a signal is credible only if it is costly to produce.
- **Martin, _Clean Code_, "Comments"**: a comment is a failure to express intent in code.

## Reasons

### [LE.R1 minimal-description-length]

Knowledge written down more than once inflates description length: duplicated blocks, semantic inversions, hand-rolled
library algorithms, dead code and comments. Each copy is another place a change must reach.

### [LE.R2 minimal-blast-radius]

Things that do not change together belong apart. Five classes in one header mean a change to any of them recompiles
every file that includes it; in a compiled language, recompile scope is the measurable proxy for this axis.

### [LE.R3 one-form-per-concept]

House style collapses configuration space: every rule removes a way the same concept could be written. If two forms of
a cached reference are both acceptable, `n` components caching one can be declared `2^n` ways, and every reader must
reason about each. One rule, one form.

### [LE.R4 minimal-path-count]

Nesting depth, chains of validity checks, and branches that need a comment to be understood all add paths a reader
must hold at once.

### [LE.R5 one-abstraction-level]

Levels stack vertically: each function works at one level and calls down into the next. Mixing levels breaks the
reader's expectation of what they will find. `LE.R25 no-low-in-high` and `LE.R26 hot-loops-stay-plain` are its two
directions.

### [LE.R6 deviation-must-cost-effort]

The cost of the explicit form is what makes a deviation a signal: a form written by reflex tells the reader nothing,
and the surrounding uniformity is what makes a real signal readable. An unmarked deviation is presumed to be reflex;
if the reason for a difference is not obvious from the code, assume there is none and conform. A marked deviation that
encodes a real distinction, such as ownership, lifetime or threading, is a signal and stays. The burden of proof is on
the author of the deviation.

### [LE.R7 count-whole-system]

An abstraction that removes three copies but adds a flag parameter, a template and a new concept can raise entropy.
Measure the system after the change, not the lines removed.

### [LE.R8 lean-towards-consolidation]

Agent-written code duplicates by default: producing code is cheap and rewarded, and nothing makes an agent tired of
writing the same thing twice. Treat every identical or near-identical block, within a file or across files, as a
consolidation candidate, and give the extracted unit a name and a home. The risk of merging two blocks that were
legitimately separate is close to zero; the cost of leaving them apart is paid on every future change.

### [LE.R9 preserve-behavioural-contract]

The contract is the boundary of entropy work. If lowering entropy requires changing behaviour, it is not a
refactoring; it needs its own specification and its own tests.

### [LE.R10 code-reads-as-correct]

Code that looks wrong is high-entropy in itself, whether or not it is wrong: every future reader must rediscover why it
works. Prefer making the assumption visible in the code (a name, a type, an assertion, moving the ordering dependency
next to its use); when the code cannot show it, a one-line why states it.

### [LE.R11 comment-states-only-intent]

Comments rot faster than any code can, and when a comment and the code disagree the reader cannot tell which is right;
only the code compiles. Everything load-bearing for the correct fulfilment of the intent must be learned by reading the
code itself. A comment explaining what code does is replaced by a rename or a named function. The language's style
skill holds the concrete comment rules.

### [LE.R12 correct-not-annotate]

A comment-to-code ratio that rises across fix cycles means the design is being papered over, not corrected. Re-examine
the assumptions the comments are defending, and change the shape instead.

### [LE.R13 merge-semantic-inversions]

`GoBack()` and `GoForward()` that differ only in `+1` and `-1` are one function taking the direction. Two copies of a
structure differing in one value are one piece of knowledge written twice.

### [LE.R14 share-overload-bodies]

A const and a non-const overload with the same body are duplicated knowledge. Factor the shared logic into one
function or a private template helper; the language's style skill names the means it allows.

### [LE.R15 use-library-algorithm]

A manual sorted insertion, find-and-remove, min or max scan, or copy-if restates an algorithm the library already
names and tests. The call names the intent; the loop makes the reader reverse-engineer it. The language's style skill
names the library calls.

### [LE.R16 no-dead-code]

Unreachable code and unused declarations cost reading time and suggest behaviour the system does not have. Version
control keeps the history. Commented-out code is dead code too; the language's style skill holds that rule.

### [LE.R17 split-by-change-reason]

A responsibility group is a cohesive unit that changes for one reason and could live in its own file:

- a type with its own API surface;
- a group of handlers forming a distinct API surface;
- logic serving a different subsystem from the file's primary concern;
- a cluster of free functions operating on the same data type or concept;
- a self-contained algorithm embedded in a larger file;
- a block of type definitions, aliases or constants serving one subsystem.

A file holding several groups that do not change together recompiles, or must be re-read, for a change to any of
them; the split's evidence is the include fan-out it shrinks. A section-header comment marks a group boundary the
author saw and did not act on.

### [LE.R18 mechanical-decomposition]

A move that also redesigns cannot be reviewed as a move: the reader must diff behaviour as well as location. The
extracted code behaves identically, and any improvement is its own later change.

### [LE.R23 max-nesting-depth]

Two levels (function scope and one conditional or loop) is normal; three (an outer and an inner loop) is occasional;
four or more is restructured. Common causes and their fixes:

- a chain of nested validity checks for a traversal: an accessor or helper that encapsulates the traversal;
- deeply nested logic that has a nameable purpose: an extracted, named function;
- a state machine whose cases hold nested conditionals: each case body becomes a named handler.

### [LE.R24 supply-missing-abstraction]

When every helper extracted from a deeply nested block needs an incoherent signature of six or more parameters, the
design is missing an axis of abstraction. A struct, a policy object, a visitor or a different data representation
removes the nesting at its source. Decomposition is a pressure cooker for auditing the design: if code resists it, the
problem is upstream.

### [LE.R25 no-low-in-high]

An orchestrator coordinates a tree of transformations through owning handles and deep-module APIs. A compiler
intrinsic, raw pointer arithmetic, manual memory management or bit manipulation in the middle of it forces the reader
to switch levels mid-thought.

### [LE.R26 hot-loops-stay-plain]

High-level work inside a tight loop is a performance footgun. Hoist it out of the loop, or restructure the data so the
loop sees plain contiguous values.
