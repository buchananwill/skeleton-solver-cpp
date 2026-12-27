---
title: "Node 10 Offsets and Faces: Implementation Units"
type: workflow
area: core
status: active
date: 2026-12-19
---

# Node 10, offsets and faces: implementation units

This file splits node 10's C++ layer, its stage tests and its proof suites into units for the standing C++ team. The
exporter and the committed data (`feature/offsets-faces-vectors`) are out of scope except where a unit waits on them. It
reorders and amends no spec. What I think should change is in the last section.

It was written read-only at `e3df45a` on `feature/standalone-solver`. I read the
[offsets and faces spec](./offsets-faces-decisions.md) ("geometry n") and its
[proof](./offsets-faces-proof-decisions.md) ("proof n"), both approved and as amended by SSC.D268. I
also read node 7's split (deleted note) for the form, SSC.D231, D251, D253, D266, D267, D268, F110, D208 and
D264, the merged `solver/`, `tests/` and `tools/oracle_reader/`, and `wall_time.h` on `feature/solver-wall-time`. I read
the TypeScript at `206b78d9` only to see where the logic divides: the checkout's HEAD is the pin and the directory has no
local change. A file that exists is given as a link, and I opened each one. A new file is given in backticks, and I opened
the directory that will hold it.

## Summary

**G1, G2, G3 and their data are merged (SSC.D356). G4 is next, once session 15's questions on it are ruled.**

- G1 creates the `skeleton_solver_geometry` target and the suite. Every other unit adds its sources to that target.
- G2 is the longest-lead piece and the riskiest for bits. It is a self-contained port of V8's `ieee754::atan2` and
  `atan`. Its source, header and notice can be written now. Its edits to the shared lists follow G1's committed draft,
  as SSC.D231 did for node 7's unit 2.
- G3 (strip types and measures) and G4 (node times) can also be written now. G4 builds only after node 7's unit 2
  (`wall_time`) merges.

**Build order.** Building and verification are serial, so this is the order of merges. Each unit lists its dependencies,
and that list is the only constraint.

| # | Unit | Geometry decisions | Depends on | Can be written alongside |
|---|---|---|---|---|
| G1 | Target, errors, checks, environment | 2–4, 7–14, 43, 46; §1's `pi` | nodes 5 and 6 (merged) | G2, G3, G4 |
| G2 | `direction_angle` (`atan2`) | 44, 51, 52 | G1 for its lists; the data's numeric vectors to close | G1, G3, G4 |
| G3 | Strip types and measures | 7, 51–53 (measures), §5 Q4 | G1 | G1, G2, G4, G6, G7 |
| G4 | Node times | 9, 11, 14, 15, 17–19, 47–49 | G1, node 7 unit 2 (`wall_time`) merged | G2, G3, G5–G8 |
| G5 | Offset projection | 5, 6, 12, 20–26 | G1, G4 | G6–G9 |
| G6 | Faces | 16, 27, 28, 53 (turns) | G1, G2 | G3, G5, G7, G8 |
| G7 | Clip and tile union | 29–31, 36, 37, 53 (stitch) | G1, G2 | G3, G5, G6, G8 |
| G8 | Street runs | 32–34, 53 (angle, bend, lengths) | G1, G2, G3 | G5–G7, G9 |
| G9 | Corner correction | 38–42, 45, 53 (mitre, least frontage) | G3, G7, G8 | G10 |
| G10 | `compute_strips` | 9, 13, 15, 35, 42, 46 | G4, G6, G7, G8, G9 | G11 |
| G11 | Geometry reader, digest and comparison (proof) | proof §1, 4, 8 | G1, G3, G4, G5; the data's format writer | G6–G10 |
| G12 | Suites and known reds (proof) | proof 8–13 | G10, G11, the data | none |
| G13 | Geometry parity (proof) | proof 10, 14 | G12; a parity harness (Q11) | none |

**What waited on work in flight at the writing, all since merged.**

- **On node 7's unit 2 (`feature/solver-wall-time`, revised, unbuilt):** G4, and through G4, G5 and G10. Nothing else.
  `exterior_graph` (`find_loop`, `get_adjacent_exterior_edge`) is merged (SSC.D266), so G8 and G9 do not wait.
  `wall_time` has its own stage rows on that branch (`solve_stages_wall_time_tests.cpp`), so node 10 writes none for
  it (geometry 48).
- **On the data (`feature/offsets-faces-vectors`, no commit yet):** G2's close needs the `direction_angle` groups
  `hostile`, `boundary` and `random` (Q3). The `sites` group comes later, from the geometry export. G11 needs the data's
  format writer, because the digest must reproduce the exporter's text byte for byte. G12 needs the geometry data.
- **On `feature/demo-document` (unmerged):** G11 should reuse its `difference_log` for `find_geometry_differences`
  (LE.R8). If G11 is built first, it duplicates that code (Q10).

**Units that touch widely included headers.**

| Header | Created or edited by | Included by |
|---|---|---|
| [tolerance_constants.h](../../solver/src/tolerance_constants.h) | G1 adds `pi` | 10 core sources and 2 test sources; the only core header node 10 edits |
| [solver/CMakeLists.txt](../../solver/CMakeLists.txt), [tests/CMakeLists.txt](../../tests/CMakeLists.txt) | G1 (the target, the link, the smoke check); every unit appends sources | every configure |
| `geometry_fusion_probe.h` | G1 creates it empty; each probed unit adds one line | every probed geometry source |
| public `strip.h`, `strip_options.h` (`<functional>`) | G3 | G8, G9, G10, G11 and the smoke |
| public `offset_projection.h`, `node_offsets.h` | G5, G4 | G5, G10, G11 and the smoke |
| public `geometry_error.h` | G1 | every public function header and G11 |
| `direction_angle.h` | G2 | G6, G7, G8 |
| `face_clipping.h` (`drop_repeated_vertices`) | G7 | G7's `tile_union`, G9, G10 |
| [test_manifest.txt](../../tests/test_manifest.txt) | every unit | a configure dependency, so every unit reconfigures |

Each new public header also reruns the configure glob over `solver/include`. **G1 should land `pi` once, early**, so
that no later unit recompiles core. **G3's two type headers should be right from G3's review**, because G8 to G11
include them.

**Fusion probes** (geometry 3, node 7 49 as amended by SSC.D231: only a source whose own code does floating-point
arithmetic):

- **With a probe (ten):** `direction_angle` (G2), `geometry_measures` (G3), `node_times` (G4), `offset_wavefront` (G5),
  `skeleton_faces` (G6), `face_clipping` and `tile_union` (G7), `street_runs` (G8), `corner_transfer` (G9) and
  `strip_decomposition` (G10). The last has a probe because its outer-contour sort subtracts signed areas.
- **Without one:** `geometry_environment` and `geometry_checks` (G1) compare or call only. `node_offsets.cpp` (G4) only
  checks and calls `node_times`.

**Where the typed quantities of decisions 51 to 53 make a unit's declarations delicate:** G3 most, then G8 and G9, then
G2, G5 and G6. Each unit lists its own cases. The rule for all of them is the same: raw doubles inside the owning source,
`.value` read at each turn, bend, sort and sum, and one wrap on return.

**Merge candidates**, if a verify cycle costs more than a unit's size: G6 with G7 (both strip inputs, about 450 lines
together); G3 into G8. G9 is the largest unit and cannot be split usefully, because its stage rows reach the transfer
only through `apply_corner_correction` (CPS.R72 declares nothing else).

## Rules for every unit

- **Geometry 43 to 46 bind every unit.** These are upstream's operations, order and comparisons.
  - Every sort is `sort_stably`, with one named comparator for each. There are four sorts: geometry 18, 24, 28 and 35.
  - No container's own order, and no standard algorithm or container that compares a double. Maps are keyed by ids or by
    bit-pattern keys, and walked in insertion order.
  - At most four parameters, every loop bounded and none recursive.
- **SSC.D251's eleven parity rules should bind these units too** (R7). One exception: the four 1e-9 tolerances are each
  declared in the one source that reads them (geometry 45), not in a tolerance header. Stage rows that exist for NaN or
  signed zero carry the `_nan` or `_signed_zero` suffix.
- **Each new geometry source joins four lists** (geometry 3): the geometry target in
  [solver/CMakeLists.txt](../../solver/CMakeLists.txt), [unity_smoke.cpp](../../tests/smoke/unity_smoke.cpp),
  [numeric_unity.cpp](../../tests/probes/numeric_unity.cpp), and, for a probed source, `geometry_fusion_probe.h`,
  joined in `is_geometry_environment_supported`. A probed source opens with `fp_guard.h` and closes with
  `fp_guard_end.h`. Each new public header joins the smoke's includes and extends the changelog line (Q12).
- **Tests follow the established form**: one suite entry, a rows header, one rows file per feature, a pun-check file.
  These files are proposals, since proof §1 names only `geometry_tests.cpp` (R6):
  - `tests/geometry_tests.cpp`, with `add_geometry_tests` in [suites.h](../../tests/suites.h);
  - `tests/geometry_rows.h`;
  - `tests/geometry_scenes.{h,cpp}`, the hand-built graphs;
  - `tests/geometry_<feature>_tests.cpp`, one per unit;
  - `tests/geometry_pun_checks.cpp` for private declarations. Public structs go in
    [public_types_pun_checks.cpp](../../tests/public_types_pun_checks.cpp).
- **Stage rows are named `skeleton.geometry.stages.<feature>.<row>`** (proof 8, 9). Each row is a hand-built graph called
  through the private header (CT.R13). Scenes build on
  [solve_stages_checks.h](../../tests/solve_stages_checks.h): `make_square_boundary`, `make_l_boundary`,
  `make_holed_boundary`, `add_hand_node` and `point`, with `make_exterior_graph`. They do not copy them.
  `feature/solver-wall-time` edits that header (+5 lines), so write against its merged form.
- **Never name a test file `geometry_checks`.** The tests' include path puts `tests/` before `solver/src`, so
  `tests/geometry_checks.h` would shadow the library's `geometry_checks.h`.
- **Unity-build names.** Every library source is one translation unit in the smoke and the probe. A file-scope name in
  `skeleton_solver::detail` that another source also defines is a redefinition there. G2's fdlibm constants are the
  live case (Q1).
- **Parallel writers can collide on helper names** (CPS.R72). Search `solver/src` for a name before adding one.

---

## Unit G1: Target, errors, checks and environment

1. **Delivers**
   - The second static target `skeleton_solver_geometry`, aliased `skeleton_solver::geometry`, linking core publicly
     (geometry 2).
   - The public `geometry_error.h`, and the private `geometry_checks.{h,cpp}`, `geometry_environment.{h,cpp}` and
     `geometry_fusion_probe.h`. The probe header starts with no declaration, and the environment check is
     `is_fp_environment_supported` alone until G2 adds the first probe.
   - `pi` in `tolerance_constants.h`, and the changelog line, which starts by naming `geometry_error.h` (geometry 4).
   - Decisions: 2, 3, 4, 7 for `geometry_error`, 8, 9 (the shared order, through `check_projectable` then the argument
     check then `check_graph_shape`), 10, 11, 12 (`check_offset`) and 14 (`check_graph_shape`, `do_loops_tile`).
     `make_geometry_error` gives one fixed sentence per kind (8).
   - Upstream it ports: `requireProjectableResult` (geometry 11) and the offset and depth guards. Decision 14's
     conditions are not upstream's (DIFF-69).
2. **Files.**
   - New in [solver/src/](../../solver/src): `geometry_checks.{h,cpp}`, `geometry_environment.{h,cpp}` and
     `geometry_fusion_probe.h`.
   - New in [solver/include/skeleton_solver/](../../solver/include/skeleton_solver): `geometry_error.h`.
   - Edited:
     - [solver/CMakeLists.txt](../../solver/CMakeLists.txt), for the new target;
     - [tolerance_constants.h](../../solver/src/tolerance_constants.h);
     - [CHANGELOG.md](../../solver/CHANGELOG.md);
     - [tests/CMakeLists.txt](../../tests/CMakeLists.txt): link `skeleton_solver::geometry`, and extend the
       smoke-and-probe source check from `core_sources` to the geometry target's sources too, without which nothing
       enforces geometry 3's lists;
     - [unity_smoke.cpp](../../tests/smoke/unity_smoke.cpp) and
       [numeric_unity.cpp](../../tests/probes/numeric_unity.cpp);
     - [suites.h](../../tests/suites.h) and [test_main.cpp](../../tests/test_main.cpp);
     - [public_types_pun_checks.cpp](../../tests/public_types_pun_checks.cpp) and the manifest.
   - New in [tests/](../../tests): `geometry_tests.cpp`, `geometry_rows.h`, `geometry_scenes.{h,cpp}`,
     `geometry_check_tests.cpp` and `geometry_pun_checks.cpp`.
   - Optional: `{"pi", numeric::pi}` in the constants table of
     [numeric_scalar_evaluations.cpp](../../tests/numeric_scalar_evaluations.cpp), if the data exports `constants pi`
     (R11).
3. **Uses**
   - Node 5: `is_fp_environment_supported`, `is_finite`.
   - Merged scope types: `solve_result`, `graph`, `offset_time`, `exterior_id`.
   - Nothing of node 7.
4. **Depends on** merged nodes 5 and 6. **Can be written alongside** G2, G3 and G4.
5. **Stage rows**:
   - `checks`:
     - `check_offset` at -1, NaN (`_nan`), -0 accepted (`_signed_zero`) and +infinity accepted;
     - `complete` false;
     - one row per condition of geometry 14 through `check_graph_shape` on the square's exterior graph, each with one
       index made out of range;
     - `do_loops_tile` true on one and two loops, and false on a gap, an overlap and an empty table;
     - one distinct sentence per kind.
   - `environment`: `is_geometry_environment_supported` false under a changed rounding mode, inside
     [fp_environment_scope](../../tests/fp_environment_scope.h).
   - **Proof rows checkable at merge:** none of proof 8's corpus rows. The `malformed.<condition>` rows need a public
     entry, and they start in G4 (Q7).
   - **Test data:** none.
6. **Fusion probe:** none. **Verify tier:** `verify all`, because the unit adds an environment check (SSC.D208, D264).
   **Typed quantities:** none beyond `offset_time`.
7. **Notes owed with it (the lead's):** the register's DIFF-06 amendment and the DIFF-69 row (spec §5 Q2 and Q3).
   Both are now in [difference-register.md](./difference-register.md).
8. **Questions:** Q5, Q6, Q7, Q9, Q12.

## Unit G2: `direction_angle`, the owned `atan2`

1. **Delivers** `direction_angle.{h,cpp}`: `compute_direction_angle`, which is `Math.atan2(direction.y, direction.x)`
   bit for bit.
   - The port is of V8 13.6.233.10's `v8::base::ieee754::atan2` and that file's `atan`. It is FreeBSD msun's variant,
     with the `m &= 1` step in the `k > 60` branch (geometry 44 as amended by SSC.D268; SSC.F110).
   - It is a guarded source with its probe. The guard turns contraction off, which F110 says V8 itself does not do on
     x64 or arm64.
   - The notice in `THIRD_PARTY_NOTICES.md` carries Sun Microsystems' 1993 notice and V8's BSD 3-clause text, naming
     `src/base/ieee754.cc` and the version. The spec allows a delegate one fetch of the notice text.
   - The unit joins node 5's suite as `skeleton.numeric.direction_angle.<group>` (proof 5, 8).
   - Decisions: 44, 51 (`direction_angle` over [-pi, pi]) and 52 (one wrap, on return).
2. **Files.**
   - New in [solver/src/](../../solver/src): `direction_angle.{h,cpp}`.
   - Edited:
     - [THIRD_PARTY_NOTICES.md](../../solver/THIRD_PARTY_NOTICES.md);
     - [numeric_vector_evaluations.cpp](../../tests/numeric_vector_evaluations.cpp), for a `direction_angle` entry by
       `of_point` if the vectors take a point (Q2);
     - the four lists, and the manifest's `skeleton.numeric.direction_angle.*` lines.
3. **Uses**
   - Nothing of the library beyond the guard and the probe macro.
   - It does not use `compute_hypotenuse_slow` or `detail::pi` unless Q1 rules so.
4. **Depends on** G1 for the target and lists. **Can be written alongside** everything; write the source first.
   - **It closes only with the vectors** (proof 5). `add_numeric_tests` makes a row for every index entry and fails
     with "no evaluation for" any primitive it lacks ([numeric_tests.cpp](../../tests/numeric_tests.cpp)).
   - So the vectors and the evaluation must arrive in one merge: G2's branch merges the data branch's numeric commit
     (Q3).
5. **Tests and proof rows:** `direction_angle.hostile`, `.boundary` and `.random`, at merge.
   - `.sites` comes with the geometry data, and becomes checkable at G12's merge or the data's.
   - SSC.D268's re-check of `atan`'s 2^-27 cutoff (netlib's is 2^-29) is this unit's. It is real only if a group hits
     the band, and the `k > 60`, `x < 0` branch only if a group hits that (R1).
   - **Test data:** the `direction_angle` vectors of the data unit.
6. **Fusion probe:** yes. **Verify tier:** `verify` unless Q9 rules a new probe an environment-check change.
   **Typed quantities:** one role, wrapped once. The body is the fdlibm port on raw doubles and word extraction.
7. **Questions:** Q1, Q2, Q3, Q4.

## Unit G3: Strip types and measures

1. **Delivers** the type-only public `strip.h` and `strip_options.h`, and the public `geometry_measures.{h,cpp}`:
   `compute_strip_area`, `compute_ring_area` and `compute_boundary_scale` (CAP-18, DIFF-14, spec §5 Q4).
   - Decisions: 7 (the pun checks of `strip`, `corner_side`, `corner_context` and `strip_options`, with
     `same_street_predicate`'s one exemption, checked through a concrete instantiation per SSC.D231 Q4), 43, 51 and
     52.
   - Upstream: `Strip`, `CornerContext`, `CornerAssignment`, `StripOptions` and `exteriorScale`. Upstream exports no
     strip area or ring area, so these follow its tests' helpers.
2. **Files.** New in [solver/include/skeleton_solver/](../../solver/include/skeleton_solver): `strip.h`,
   `strip_options.h` and `geometry_measures.h`. New in [solver/src/](../../solver/src): `geometry_measures.cpp`. New
   `tests/geometry_measure_tests.cpp`. Edits to the shared lists, the changelog line and the pun checks.
3. **Uses**
   - Node 5: `compute_signed_area`, `minimum`, `maximum`, `compute_hypotenuse_slow`, `std::fabs`.
   - Scope: `offset_time`, `exterior_id`, `vector2`, `strong_value`.
4. **Depends on** G1. **Can be written alongside** G1, G2, G4, G6 and G7.
5. **Rows:**
   - `skeleton.geometry.measures.<row>` (proof 8): a clockwise square's ring area negative and its strip area positive;
     a hole's area subtracted; a far translation keeping the relative shoelace's area; boundary scale as the bounding
     diagonal, and 1 for a point; this plan said 1 for an empty span
     too, and +infinity was built, a known defect whose row turns red when the freeze lifts (SSC.F175, SSC.D612).
   - **Proof rows checkable at merge:** proof 8's `measures` rows.
   - **Test data:** none.
6. **Fusion probe:** yes (`geometry_measures`).
7. **Typed quantities (delicate):**
   - `previous_side` and `next_side` wrap the struct `corner_side`, so a classifier reads
     `context.previous.value.frontage.value`.
   - Three members share their type's name, so the qualified spelling of §1 is required, not stylistic. Unqualified,
     `interior_angle interior_angle;` is ill-formed under GCC ("changes meaning"). The three are
     `skeleton_solver::interior_angle interior_angle`, `std::optional<skeleton_solver::min_edge_length> min_edge_length`
     and the same for `mitre_tolerance`.
   - `corner_side::strip` is a `strip_index` member named like the struct `strip`, which is legal only because `strip`
     is not used earlier in the class.
   - `strip_boundary` and `strip_frontage` wrap the vectors, so every later reader writes `.value`.
   - `compute_strip_area` subtracts as doubles and wraps the difference once (geometry 52).
8. **Questions:** none.

## Unit G4: Node times

1. **Delivers**
   - The public `node_offsets.{h,cpp}`: `compute_node_offsets` and `compute_max_offset`, each running geometry 9's
     checks.
   - The private `node_times.{h,cpp}`: `find_node_offsets` and `find_largest_offset`.
   - Decisions: 15 (no dating wall, no time), 17, 18 with its worked example, 19, 47, 48 (G1's `check_graph_shape` runs
     before `find_dating_wall` reads the graph) and 6 (indexed by node id).
   - Upstream: `computeNodeOffsets`, `rederiveInteriorNodeOffsets`, `largestOffset`,
     `canonicaliseSimultaneousOffsets`, `simultaneousOffsetSets`, `representativeOffset`, `computeMaxOffset` and
     `SIMULTANEITY_RELATIVE_TOLERANCE`.
2. **Files.** New in `solver/include/skeleton_solver/`: `node_offsets.h`. New in `solver/src/`: `node_offsets.cpp` and
   `node_times.{h,cpp}`. New `tests/geometry_node_time_tests.cpp` and `tests/geometry_malformed_tests.cpp`. Edits to
   the shared lists and the changelog line.
3. **Uses**
   - Node 7 unit 2: `find_dating_wall` and `distance_to_wall_line` (`wall_time.h` on `feature/solver-wall-time`, as
     node 7 §1 declares them).
   - Node 5: `arrival_moment_ulps`, `double_epsilon` and `sort_stably`.
   - G1: `check_projectable`, `check_graph_shape` and `make_geometry_error`.
4. **Depends on** G1 and node 7 unit 2's merge. **Can be written now** against that branch's `wall_time.h`, alongside
   G2, G3 and G5 to G8.
5. **Stage rows** (`node_times`):
   - an exterior node at +0, and an interior node at distance over weight;
   - a node without a dating wall has no time;
   - 18's worked example: 1, 1 + 2^-52 and 2 give one set at 1;
   - +0 and -0 as one key (`_signed_zero`), and every NaN as one key (`_nan`);
   - a later member winning only by a strictly smaller distance;
   - 19's strict `>`, so a NaN never wins (`_nan`).
   - `malformed.<condition>`: one row per geometry 14 condition, asserting `malformed_result` from both entries under
     the sanitisers.
   - **Proof rows checkable at merge:** `malformed.*` for these two entries.
   - **Test data:** none. Proof 11's first invariant on the corpus waits for G12.
6. **Fusion probe:** `node_times` yes; `node_offsets.cpp` no.
   **Typed quantities:** `node_offsets` holds `std::optional<offset_time>`, and the body groups, sorts and averages raw
   doubles, wrapping each time once.
7. **Questions:** Q7.

## Unit G5: Offset projection

1. **Delivers** the public `offset_projection.h` (types) and `offset_wavefront.{h,cpp}`: `project_offset_wavefront`.
   - Upstream: `collectAliveBisectors`, `bisectorPositionAtOffset`, `segmentsAlongExteriorEdge`, `makeEndpoint`,
     `segmentHasLength`, `makeRing`, `chainBisectorIds`, `assembleRings`, `emptyProjection` and `projectWavefront`.
     `computeOffsetRings` and `computeOffsetRingsDetailed` are not ported (geometry 5).
   - Decisions: 5, 6 (rings carry `segment_walls`; no echoed offset), 7, 12, 15 (an interior edge without a target is
     skipped), and 20 to 26 with their worked examples.
2. **Files.** New in `solver/include/skeleton_solver/`: `offset_projection.h` and `offset_wavefront.h`. New in
   `solver/src/`: `offset_wavefront.cpp`. New `tests/geometry_projection_tests.cpp`. Edits to the shared lists, the
   changelog line, the public pun checks, and `geometry_malformed_tests.cpp`, adding this entry to each row.
3. **Uses**
   - Node 5: `project_from_perpendicular`, `position_along_ray`, `ray`, `dot`, `subtract`, `are_same_point` with
     `arithmetic_same_point_box`, `is_truthy` and `sort_stably`.
   - G4: `find_node_offsets` and `find_largest_offset`.
   - G1: the checks.
4. **Depends on** G1 and G4. **Can be written alongside** G6 to G9.
5. **Stage rows** (`projection`):
   - 21's worked example, both ends of the lifetime;
   - a NaN end leaves a bisector alive (`_nan`);
   - 24's endpoint tie: an opening at 0, a closing and an opening at 2;
   - a pending opening kept against a later one;
   - `no_successor`, `rejoined_mid_chain` (proof 6 allows the corpus none, so this row is its proof) and a degenerate
     cycle with fewer than three kept segments;
   - vertex `i`'s segment ends at vertex `i + 1`;
   - empty at and beyond the largest offset;
   - +infinity projects nothing; -0 is accepted (`_signed_zero`);
   - a holed scene giving a clockwise outer ring and a counter-clockwise hole ring (26).
   - **Proof rows checkable at merge:** `malformed.*` for this entry.
6. **Fusion probe:** yes.
7. **Typed quantities:**
   - The calls take node 5's roles, never new ones: `bisector_basis`, `wall_basis`, `perpendicular_distance` for
     `(offset - birth) * weight`, and `ray_distance`.
   - `chain_start` and `chain_end` wrap `vector2`; `cycle_segment_count` and `kept_segment_count` are `int` roles.
8. **Questions:** none.

## Unit G6: Faces

1. **Delivers** `skeleton_faces.{h,cpp}`: `trace_face`, with the fallback walk.
   - Upstream: `traceFace`, `faceIncidence`, `otherEnd`, `nextByAngle`, `buildAdjacency` and `traceFaceByGeometry`.
   - Decisions: 16, 27, 28 (the adjacency built only when the fallback runs is allowed) and 53, for the turn, the
     `2 * pi` raise and the sort of a node's neighbours on angle.
2. **Files.** New in `solver/src/`: `skeleton_faces.{h,cpp}`. New `tests/geometry_face_tests.cpp`. Edits to the shared
   lists.
3. **Uses**
   - G2: `compute_direction_angle`.
   - G1: `pi`.
   - Node 5: `subtract` and `sort_stably`.
4. **Depends on** G1 and G2. **Can be written alongside** G3, G5, G7 and G8.
5. **Stage rows** (`faces`):
   - the square's and the L's faces from each wall;
   - one candidate taken, none turning back along the arrival, and of several the smallest counter-clockwise turn by
     strict `<`;
   - a walk past twice the nodes plus eight that falls back;
   - each fallback failure as `untraceable_face`: a node with no neighbour, an arrival missing from the neighbour list,
     and a walk past its bound (proof 9).
   - **Proof rows checkable at merge:** proof 9's fallback rows.
6. **Fusion probe:** yes.
7. **Typed quantities:** a turn is `to.value - from.value`, raised while at most 0. The raise runs at most once, since
   both angles lie in [-pi, pi], and a NaN exits the loop: state the bound for CSAFE.R16. The neighbour comparator reads
   `.value`.
8. **Questions:** none.

## Unit G7: Clip and tile union

1. **Delivers** two sources.
   - `face_clipping.{h,cpp}`: `face_point`, `crossing_cache`, `clip_face` and `drop_repeated_vertices`. Upstream:
     `makeCrossingLookup`, `clipFaceToDepth`, `dropRepeatedVertices` and `samePoint`.
   - `tile_union.{h,cpp}`: `unite_tiles`. Upstream: `unionOfTiles`, `stitchContours`, `sharpestClockwiseTurn` and
     `positionKey` as bit-pattern keys.
   - Decisions: 29 (`clip_depth_epsilon`, declared here), 30, 31, 36, 37 and 53, for the stitch's deltas.
2. **Files.** New in `solver/src/`: `face_clipping.{h,cpp}` and `tile_union.{h,cpp}`. New
   `tests/geometry_clip_tests.cpp`. Edits to the shared lists and the private pun checks (`face_point`,
   `crossing_cache`).
3. **Uses**
   - G2: `compute_direction_angle`.
   - G1: `pi`.
   - Node 5: `subtract`.
4. **Depends on** G1 and G2. **Can be written alongside** G3, G5, G6 and G8.
5. **Stage rows** (`clip`, `union`):
   - inclusion at `depth + 1e-9`;
   - each crossing computed once from the lower node id, with zero span, both clamps, and a NaN fraction that
     interpolates (`_nan`);
   - repeats dropped with -0 equal to +0 (`_signed_zero`), wrap included;
   - opposite segments cancelling;
   - a key counted to zero and back keeping its first insertion (proof 9);
   - -0 and NaN keys, and the last-written point;
   - the stitch's sharpest clockwise turn by strict `<`;
   - a walk that stops or passes the points plus two being dropped;
   - a closed walk kept only with three or more vertices.
   - **Proof rows checkable at merge:** proof 9's key-to-zero row.
6. **Fusion probe:** yes, two (`face_clipping`, `tile_union`).
7. **Typed quantities:** `face_point::offset` and `crossing_cache::depth` are `offset_time`, compared as
   `.value <= depth.value + clip_depth_epsilon`. The stitch's delta loops run at most once each way.
8. **Questions:** none.

## Unit G8: Street runs

1. **Delivers** `street_runs.{h,cpp}`: `group_runs`, `merge_short_runs`, `compute_interior_angle` and
   `compute_wall_length`.
   - Upstream: `groupIntoRuns`, `groupLoopIntoRuns`, `mergeShortRuns`, `mergeShortRunsOfLoop`, `interiorAngleAt`,
     `exteriorEdgeLength` and `exteriorEdgeEnd`.
   - Decisions: 32, 33, 34 with its worked example, 42 for the predicate, 51 (`wall_length`) and 53.
2. **Files.** New in `solver/src/`: `street_runs.{h,cpp}`. New `tests/geometry_run_tests.cpp`. Edits to the shared
   lists and the private pun checks (`compute_interior_angle`'s parameter list).
3. **Uses**
   - Node 7 unit 1 (merged): `find_loop` and `get_adjacent_exterior_edge`, from
     [exterior_graph.h](../../solver/src/exterior_graph.h).
   - G2: `compute_direction_angle`.
   - G3: `same_street_predicate`, `min_edge_length`, `interior_angle` and `wall_length`.
   - Node 5: `compute_hypotenuse_slow` and `std::fabs`.
4. **Depends on** G1, G2 and G3. **Can be written alongside** G5 to G7 and G9.
5. **Stage rows** (`runs`):
   - a loop of no edge, and a loop of one edge with no call;
   - the predicate called once per edge in id order with its clockwise neighbour;
   - an empty predicate making no call;
   - all true giving one run, and runs starting at the first edge whose predecessor did not merge;
   - merging only above zero and while a loop has more than two runs;
   - the bend by strict `<`, and a run's length growing by the absorbed sum;
   - 34's square at (0, 1) giving pi/2, and a reflex corner above pi;
   - two loops never merging across.
6. **Fusion probe:** yes.
7. **Typed quantities (delicate):**
   - `interior_angle` is built from two `direction_angle`s' `.value`, raised and lowered, then wrapped. Both loops run at
     most once.
   - The bend is `fabs(angle.value - pi)`.
   - Run lengths are raw sums of `compute_wall_length(...).value`, compared `>= floor.value`.
8. **Questions:** none.

## Unit G9: Corner correction

1. **Delivers** `corner_transfer.{h,cpp}`: `apply_corner_correction` and everything it calls.
   - Upstream: `cornersBetweenStrips`, `mitreClassifier`, `applyCornerCorrection`, `polylineLength`, `findSeam`,
     `cutPointOnEdge`, `segmentsProperlyCross`, `cutStaysInside`, `spliceCyclicRun` and `transferCorner`.
     `containsPoint` is node 5's `is_point_in_polygon`.
   - Decisions: 38 with its worked example, 39 to 42, 45 (`frontage_scale_fraction`, `cut_fraction_epsilon` and
     `segment_cross_sine_epsilon`, declared here) and 53.
   - This is the largest unit, at about 380 upstream lines with comments.
2. **Files.** New in `solver/src/`: `corner_transfer.{h,cpp}`. New `tests/geometry_corner_tests.cpp`. Edits to the
   shared lists.
3. **Uses**
   - G8: `compute_interior_angle` and `compute_wall_length`.
   - G7: `drop_repeated_vertices`.
   - G3: `compute_boundary_scale`, `strip` and `strip_options`.
   - Node 7: `find_loop`.
   - Node 5: `compute_hypotenuse_slow`, `is_point_in_polygon` and `std::fabs`.
4. **Depends on** G3, G7 and G8. **Can be written alongside** G10 (against its declarations).
5. **Stage rows** (`corners`), on hand-built graphs and strips:
   - 38's worked example, and ties going to the previous strip;
   - the caller's classifier called once per corner in loop-then-strip order, with upstream's context;
   - none in a loop of one strip, and none across loops;
   - the least frontage both ways (40);
   - each refusal of a transfer (proof 9): boundary under three, no seam, donor frontage under two, the foot outside
     (1e-9, 1 - 1e-9), the chord crossing, the midpoint outside or in a hole, and the surviving frontage short;
   - the retreat to a shallower apex;
   - both splices from identical positions;
   - a later transfer seeing the earlier one's frontage;
   - a throwing classifier leaving the strips unchanged (42).
6. **Fusion probe:** yes.
7. **Typed quantities (delicate):**
   - The mitre classifier reads `context.interior_angle.value` and `context.previous.value.frontage.value`.
   - The least frontage is `min_edge_length->value`, or `compute_boundary_scale(positions).value * 1e-9`. The boundary
     scale takes a span, so the exterior nodes' positions are copied once into a vector.
   - Frontage lengths are summed raw and wrapped into `frontage_length` for the context.
8. **Questions:** none.

## Unit G10: `compute_strips`

1. **Delivers** the public `strip_decomposition.{h,cpp}`: `compute_strips`.
   - It runs the checks in geometry 9's order: environment, `complete`, depth, minimum edge length, mitre tolerance
     (13), graph shape, no exterior edge giving no strip, then loop tiling.
   - Then it traces and clips every face, groups and merges the runs, and assembles each strip (35): faces of three or
     more vertices; one face kept, or several united; outer and hole contours by `compute_signed_area`; the outer
     contours sorted most negative first; the weights copied; the frontage.
   - Then corner correction.
   - Decisions: 9, 13, 15 (a face point without a time reads +0), 35, 42 end to end, and 46.
2. **Files.** New in `solver/include/skeleton_solver/`: `strip_decomposition.h`. New in `solver/src/`:
   `strip_decomposition.cpp`. New `tests/geometry_strip_tests.cpp`. Edits to the shared lists, the changelog line
   (which then names all eight headers), and `geometry_malformed_tests.cpp`, adding this entry.
3. **Uses**
   - G1: the checks.
   - G4: `find_node_offsets`.
   - G6: `trace_face`.
   - G7: `clip_face` and `unite_tiles`.
   - G8: `group_runs` and `merge_short_runs`.
   - G9: `apply_corner_correction`.
   - Node 5: `compute_signed_area` and `sort_stably`.
4. **Depends on** G4 and G6 to G9. **Can be written alongside** G11.
5. **Stage rows** (`strips`):
   - the error order of geometry 9, one row per adjacent pair;
   - no exterior edge giving no strip before the loop check;
   - a loop table that does not tile, refused (Q5);
   - the minimum edge length and tolerance bounds of 13: zero merging nothing, pi accepted, the next double above
     refused;
   - a zero-area contour being neither outer nor hole;
   - an empty boundary at depth 0;
   - at depth 1, one strip per wall with its frontage on the square (proof 11's fraction-1 invariant by hand);
   - the callbacks' order and number end to end (42).
   - **Proof rows checkable at merge:** `malformed.*` complete for all four entries.
6. **Fusion probe:** yes (the area sort).
7. **Typed quantities:** `options.depth`, `min_edge_length->value` and `mitre_tolerance->value <= pi`.
8. **Questions:** Q5, Q12.

## Unit G11: Geometry reader, digest and comparison (proof)

1. **Delivers** proof §1's reader declarations: `read_geometry_index`, `read_geometry_case`, `make_geometry_path`, the
   three `compute_digest` overloads (FNV-1a over the values-form text, numbers as 16 hex digits, any NaN as
   `7ff8000000000000`, per proof 4) and `find_geometry_differences` (by bits, NaN equal to NaN, per proof 8).
2. **Files.**
   - New in [tools/oracle_reader/include/skeleton_solver_oracle/](../../tools/oracle_reader/include/skeleton_solver_oracle):
     `geometry_record.h`, holding the §1 types.
   - New in [tools/oracle_reader/src/](../../tools/oracle_reader/src): `geometry_index.cpp`, `geometry_record.cpp`,
     `geometry_digest.cpp`, `geometry_comparison.cpp`, and a kind-name table for `geometry_error_kind`.
   - Edited: [tools/oracle_reader/CMakeLists.txt](../../tools/oracle_reader/CMakeLists.txt).
   - Reader rows in `tests/`, in the form of `oracle_reader_boundary_*`.
3. **Uses** the public types of G1, G3, G4 and G5 (headers only: the reader links core, and these headers need no
   geometry symbol), node 4's `read_result`, and `demo/document`'s `difference_log` once merged.
4. **Depends on** G1, G3, G4 and G5, and on the data's `geometry_format.mjs`, whose exact text the digest must
   reproduce. **Can be written alongside** G6 to G10.
5. **Rows:** planted texts for each record and each fault; the digest of a known text; NaN canonicalised; the index row
   once the data lands.
6. **Fusion probe:** not a library source.
7. **Questions:** Q8, Q10.

## Unit G12: Suites and known reds (proof)

1. **Delivers** `values.<id>`, `digests.<id>`, `refusals.<id>` and `invariants.<id>` (proof 8, 10 and 11), the known
   reds of proof 12 in the manifest, and proof 13's stop rule.
   - The invariants are computed by the test's own arithmetic, with an absolute shoelace as
     `wavefront-measurement-helpers.ts` writes it.
   - The test-side query options come from the record: merge groups by an integer `floor(a / n) == floor(b / n)`
     predicate, standing in for node 11's `makeMergeGroupPredicate` (Q13), and the always-`previous`, always-`next` and
     recording classifiers.
2. **Files.** New `tests/geometry_corpus_tests.cpp` and `tests/geometry_invariants.{h,cpp}`, plus manifest lines. Notes
   are the lead's: the new issue `medoid-moves-faces` and the row names in
   [ISSUE-offset-rings-lost-beside-event](./ISSUE-offset-rings-lost-beside-event.md) and
   [ISSUE-consumer-bars-in-caller-units](./ISSUE-consumer-bars-in-caller-units.md).
3. **Uses** every public entry, the reader (G11) and node 4's case reader for the recorded results (geometry 47).
4. **Depends on** G10, G11 and the data.
5. **Proof rows:** every row of proof 8 that needs the corpus. The reds must be exactly proof 12's five.
6. **Questions:** Q13.

## Unit G13: Geometry parity (proof)

- Puts every geometry record, sound or not, into the parity check (proof 10, oracle 50), and closes the node on
  a Linux `verify all` and `oracle check` (proof 14, SSC.D617).
- Node 7's unit 23 creates `tests/parity/main.cpp`. If node 10 gets there first, one of the two must create the harness
  (Q11).

## Shared files and in-flight collisions

- **Every unit appends to the same files:** the geometry target's list, the smoke, the unity probe, the manifest,
  `geometry_rows.h`, `geometry_tests.cpp`, and for probed units `geometry_fusion_probe.h` and
  `geometry_environment.cpp`.
- **`feature/solver-wall-time` edits** [solver/CMakeLists.txt](../../solver/CMakeLists.txt) (core list),
  [tests/CMakeLists.txt](../../tests/CMakeLists.txt), the smoke, the unity probe, `fusion_probe.h`,
  `fp_environment.cpp`, `solve_stages_checks.{h,cpp}` and the manifest. Each meets G1's edits textually.
- **`feature/demo-document` edits** [tests/CMakeLists.txt](../../tests/CMakeLists.txt), `suites.h`, `test_main.cpp`,
  the manifest (+1,271 lines) and [tools/oracle_reader/CMakeLists.txt](../../tools/oracle_reader/CMakeLists.txt).
  That meets G1's suite registration and G11's reader list.
- **The data branch** touches `tools/oracle/` and `tests/oracle/`. If it also writes the numeric manifest lines or the
  numeric index before G2's evaluation exists, the numeric suite goes red (Q3).

## Questions

- **Q1. Does the `atan2` port use `detail::pi`, and how are its constants named?**
  - fdlibm's own `pi` is the same double as `Math.PI`.
  - In the unity smoke and probe, a second `pi`, `tiny` or `zero` in `skeleton_solver::detail` is a redefinition.
  - fdlibm's other names (`pi_o_2`, `pi_lo`, `atanhi`, `atanlo`, `aT`) would also be new library-wide names.
  - Its helper `atan` would sit in `detail` beside `::atan`.
  - I suggest a distinct, port-faithful set of names (for example a nested namespace for the port), with `atan` renamed,
    and fdlibm's constant literals kept as the source writes them, so the port can be read against `ieee754.cc`.
- **Q2. In what order do the `direction_angle` vectors give their inputs?** Proof 5 does not say whether it is a point
  `x y` (node 5's `of_point` form, which fits `compute_direction_angle(vector2)`) or `Math.atan2`'s `y x`. This is a
  contract between G2 and the data unit.
- **Q3. How do the vectors and the evaluation land together?** I suggest the data unit puts the three non-`sites` groups,
  their index lines and their manifest lines in one early commit that G2's branch merges. The `sites` group follows with
  the geometry data.
- **Q4. May G2 merge before the vectors exist, on stage rows of the C standard's exact special cases?** These would be
  the signed zeros, infinities and NaN, with `pi` and `pi / 2` as their bits. Or does it wait, as proof 5 implies?
- **Q5. What kind does `compute_strips` return for a loop table that does not tile, upstream's empty `loops`
  included?** Geometry 9 requires the check, and geometry 14's list of `malformed_result` conditions does not name it.
- **Q6. Does `check_projectable` include the environment check?** I suggest it does both, in geometry 9's order, so the
  four entries cannot diverge.
- **Q7. Are the `malformed.<condition>` rows one row per condition asserting every entry?** I have them extended by G5
  and G10 as each entry lands.
- **Q8. Who owns the reader part?** I gave it to G11, as node 7's split did for `solve_index`. Proof §1 puts it in
  `tools/oracle_reader`, and the data branch writes `tools/oracle`.
- **Q9. Is a new probe joined into `is_geometry_environment_supported` a change to "the environment check" (SSC.D208,
  D264)?** If so, nine units close on `verify all`, and the merge candidates above matter. Node 7's Q1 asked the same
  and I found no ruling.
- **Q10. Must G11 wait for `feature/demo-document`?** That way `find_geometry_differences` reuses its `difference_log`
  instead of a second copy.
- **Q11. Which node creates the parity harness, if node 10's proof precedes node 7's unit 23?**
- **Q12. How does the changelog's one line (geometry 4) grow?** I have it extended as each public header lands, so the
  changelog is true at each merge.
- **Q13. May G12 restate `makeMergeGroupPredicate` test-side as integer grouping?** It is node 11's (geometry 1), and
  the digest-form sweep queries record no predicate answers.

## What I think should change (recommendations, not amendments)

- **R1.** Proof 5: add to `boundary` the band where `atan`'s cutoff differs (|y/x| in (2^-29, 2^-27)) and the
  `k > 60`, `x < 0` branch. Or have the exporter count both, as proof 6 counts branches. SSC.D268's re-check is real
  only if a vector hits them.
- **R2.** Proof 5 or §1: fix the `direction_angle` input order (Q2).
- **R3.** Geometry 14: name the kind of a loop table that does not tile (Q5), probably `malformed_result`.
- **R4.** Geometry 44: say whether the port keeps its own constants, and require unity-safe names (Q1).
- **R5.** Geometry §1: state in `check_projectable`'s comment that it covers the environment and `complete` (Q6).
- **R6.** Proof §1: name the test layout (entry, rows header, one rows file per feature, `geometry_pun_checks.cpp`,
  scenes), and forbid `tests/geometry_checks.h`, which would shadow the library header.
- **R7.** Extend SSC.D251's eleven rules to node 10's units, with geometry 45 overriding the tolerance-header rule.
- **R8.** Geometry 50's table: add G2's wait on the numeric vectors, G11's wait on the data's format writer, and the
  `sites` group's wait on the geometry export.
- **R9.** Proof 10 and 14: name who owns the geometry half of parity (Q11).
- **R10.** Geometry 4: say that the line grows per header (Q12).
- **R11.** Proof 5: the exporter adds `constants pi`, so `Math.PI`'s bits are checked as node 5's constants are.
- **R12.** Later, and not for this node: `previous_side` and `next_side` wrap a struct, so a caller's classifier reads
  `.value.frontage.value`. If the opt-in ruling of spec §5 Q7 comes, consider two plain structs for the sides instead.
