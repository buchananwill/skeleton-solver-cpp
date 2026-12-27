# Changelog

This directory is vendored by copying it alone, and this file says what each version changes for a copy of it.

## Versioning policy

- A version number promises both the API and the solved output, even output that was wrong, because a user may depend
  on it.
- Major: the API no longer matches, or an input that was solved gives different output. Losing a solve, so that an
  input that was solved is now refused, incomplete or crashing, is major. A changed default is major, as it changes
  output. Dropping a platform or compiler, or requiring a newer C++ standard, is major.
- Minor: an input that crashed now returns, or an input that was refused safely is now solved. A change from one failure
  to another, such as a different refusal kind for the same input, is minor. Adding a platform is minor.
- Patch: neither the API nor any output moves, as with a pure optimisation. The wording of a detail string is patch,
  because it is not contract.
- Before 1.0, what would be major raises the minor version, and the entry marks it as breaking.
- Output is every bit of a successful result, with its numbering, order and informational diagnostics. A change to any of
  them is major, whether it comes from an accuracy fix, a better result, a faster algorithm that breaks ties differently,
  or a determinism fix that moves one platform.
- An input counts as solved when its result is complete. The partial graph of an incomplete solve is not promised.
- An API change that can break or misdirect a caller is major: a field inserted, appended or reordered, a parameter or
  overload added to an existing function, or a variant alternative added. An appended enum value and a deprecation are
  minor, because they break only builds that treat warnings as errors, so callers keep a `default` branch.
- Every entry lists API changes, output changes and upgrade steps separately, each output change citing the decision that
  made it, with "none" written where there is none.
- A release is an annotated `vX.Y.Z` tag that is never moved, and this directory at that tag is exactly what is
  vendored. Between releases the version carries a `-dev` suffix, so a copy taken from an untagged commit cannot pass
  for a release.
- The version covers this directory alone: a change outside it does not move it.

## 0.1.0-dev

### API changes

- Added the public headers `skeleton_solver/version.h` and `skeleton_solver/strong_value.h`.
- `strong_value` has no `==` where its value type is floating-point.
- Added the declarations of the input and output types, with no function, in the public headers `vector2.h`,
  `floor_lengths.h`, `winding_policy.h`, `element_ids.h`, `graph.h`, `loop_map.h`, `normalisation.h`, `diagnostic.h`,
  `input_refusal.h`, `solve_result.h` and `stepped_solve_result.h` under `skeleton_solver/`.
- Added `refusal_kind::extent_out_of_range`, and the public headers `hole.h`, `solve_options.h`, `canonical_polygon.h`,
  `canonicalise_for_solve.h`, `normalisation_conversions.h`, `diagnostic_blocking.h` and `skeleton_hole_count.h` under
  `skeleton_solver/`, which declare `canonicalise_for_solve`, the six conversions across a normalisation
  (`normalise_position`, `denormalise_position`, `normalise_length`, `denormalise_length`, `normalise_area` and
  `denormalise_area`), `is_blocking` and `count_skeleton_holes`, with their types.
- Added the static target `skeleton_solver::geometry`, which links `skeleton_solver::core` and holds the geometry
  layer, and the public headers `geometry_error.h` (`geometry_error`, `geometry_error_kind`), `strip.h` and
  `strip_options.h` (types alone: `strip`, `strip_options` and theirs) and `geometry_measures.h`
  (`compute_strip_area`, `compute_ring_area` and `compute_boundary_scale`, with `strip_area`, `ring_area` and
  `boundary_scale`) under `skeleton_solver/`.
- Removed, unreleased, the corner policy of `strip_options` with the corner correction, which leaves the geometry layer
  (SSC.D645, SSC.D647): `corner_assignment`, `frontage_length`, `corner_side`, `previous_side`, `next_side`,
  `corner_context`, `mitre_tolerance`, `corner_classifier`, `wall_length`, `interior_angle`, the members
  `strip_options::mitre_tolerance` and `strip_options::classify_corner`, and
  `geometry_error_kind::invalid_mitre_tolerance`.
- Renamed, unreleased (SSC.D682, SSC.D685): `same_street_predicate` to `same_run_predicate`,
  `strip_options::same_logical_street` to `strip_options::same_run`, `strip_frontage` to `strip_wall_path` and
  `strip::frontage` to `strip::wall_path`. `strip_index` moved from `strip_options.h` to `strip.h`.
- Added the public headers `skeleton_solver/solve_skeleton.h` and `skeleton_solver/solve_skeleton_stepped.h`, which
  declare `solve_skeleton` and `solve_skeleton_stepped`, the first solves.

### Output changes

- A holed input whose first step of several rings was refused as `multi_ring_step_refused` is now solved as the
  TypeScript solver solves it: a step of several rings that holds a ring of fewer than three bisectors is refused
  (holed solver decisions 4 and 48, approved under SSC.D328).

### Upgrade steps

none
