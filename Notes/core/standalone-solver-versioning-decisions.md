---
title: "Standalone Solver Versioning: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-24
part_of: [standalone-solver-scope-decisions.md]
---

# Standalone Solver Versioning

The decisions of the [scope spec](./standalone-solver-scope-decisions.md) on what a version promises and what counts as a
change, moved here whole when that spec passed its line budget. The user's approval of the scope spec (SSC.D51) and
its rulings on 57 (SSC.D42, SSC.D49) stand, no text changed, and each keeps its number, so "scope n" still names one
decision in one of the two files.

## 2. Decisions / Specification

### Versioning

56. **A vendored copy identifies itself**: `solver/` carries its version in a public header, as compile-time constants,
    and its own `CHANGELOG.md`.
57. **A version number promises both API and solved output**, even output that was wrong, because a user may depend on
    it:
    - **major**: the API no longer matches, or an input that was solved gives different output;
    - **minor**: an input that crashed now returns, or an input that was refused safely is now solved;
    - **patch**: neither the API nor any output moves, as with a pure optimisation;
    - before 1.0, what would be major raises the minor version, and the changelog marks it as breaking.
58. **Every release's changelog entry lists API changes, output changes and upgrade steps separately**, each output
    change citing the decision that made it, with "none" written where there is none.
59. **A release is an annotated `vX.Y.Z` tag that is never moved**, and `solver/` at that tag is exactly what is
    vendored, with no export or generation step, so a diff against the tag shows a downstream copy's local edits.
60. **Between releases the version carries a `-dev` suffix**, so a copy taken from an untagged commit cannot pass for a
    release.
61. **1.0 is declared by the user**, and waits on no downstream wrapper.

### What versioning counts

69. **An input counts as solved when its result is complete**; the partial graph of an incomplete solve is not promised.
70. **Losing a solve is major**: an input that was solved and is now refused, incomplete or crashing.
71. **A change among failures is minor**, such as a different refusal kind for the same input.
72. **Output is every bit of a successful result** of Core, Geometry, Parcels and the sanitiser, with numbering, order and
    informational diagnostics, so a change to any of them is major, whether it comes from an accuracy fix, a better
    result, a faster algorithm that breaks ties differently, or a determinism fix that moves one platform.
73. **A changed default is major**, although the API still matches, because it changes output.
74. **The wording of detail strings is patch**, because it is not contract.
75. **An API change that can break or misdirect a caller is major**: a field inserted, appended or reordered, a parameter
    or overload added to an existing function, or a variant alternative added.
76. **An appended enum value and a deprecation are minor**, because they break only builds that treat warnings as errors;
    callers are told to keep a `default` branch.
77. **Dropping a platform or compiler, or requiring a newer C++ standard, is major**, and adding a platform is minor.
78. **The version covers `solver/` alone**, so a change to the demo, the tests, the tools or an engine package does not
    move it.
