# Changelog

This file says what each version of the crate `skeleton_solver_bevy` changes. The crate's version is its own: it
follows the policy of [`solver/CHANGELOG.md`](../../solver/CHANGELOG.md) applied to its Rust API, and each entry names
the library version it wraps. Under each version's heading, a line per platform states where `bevy: PASS` was seen.

## 0.1.0-dev

Wraps `solver/` 0.1.0-dev.

### API changes

- Added the plain functions `solve_skeleton`, `solve_skeleton_stepped`, `canonicalise_for_solve` and `is_blocking`,
  the six conversions across a `Normalisation` (`normalise_position`, `denormalise_position`, `normalise_length`,
  `denormalise_length`, `normalise_area` and `denormalise_area`) and `library_version`, with their types: the input
  (`Vector2`, `WindingPolicy`, `Hole`, `SolveOptions`), the ids and indices, the graph, the results, the diagnostics,
  the refusal and the canonical polygon.
- Added `SkeletonSolverPlugin`, which solves each added or changed `SkeletonInput` in `PostUpdate` through
  `solve_changed_inputs` and inserts its `SkeletonOutcome`.

### Output changes

- None: the crate returns the bits of the `solver/` it wraps.

### Upgrade steps

- None.
