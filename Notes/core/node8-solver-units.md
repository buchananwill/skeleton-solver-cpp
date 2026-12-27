---
title: "Node 8 Holed Solver: Implementation Units"
type: workflow
area: core
status: active
date: 2026-12-23
---

# Node 8's holed solver: implementation units

This file splits node 8's C++ solver, its stage tests, its proof suites and the oracle work they read into units for the
standing C++ team. It reorders no spec and decides nothing: both specs are `implementing` (SSC.D536), what it asked is
under
[Questions](#questions), and what I measured is marked.

It was written at `ee5865a` on `docs/node8-units`. I read the [holed solver](./holed-solver-decisions.md) ("node 8 n")
and
[holed proof](./holed-solver-proof-decisions.md) ("proof n") specs, the [seam report](./node8-seam-report.md), SSC.D323,
D327, D328, D354, D368, D369, D393, D527 and D528, the merged `solver/src` and `tests/`, `tools/oracle/`, and the
TypeScript at the pin `6ae0121` only to see where the logic divides. Since `206b78d` the pin changes one file of
`straight-skeleton`, `solver-context.ts` (`git diff --stat`), so every site node 8 ports reads as the spec read it. A
file
that exists is a link, and I opened each one. A new file is in backticks, and I opened the directory that will hold it.

## Summary

**First wave: H1 to H8 and T1, with E1 beside them.** They own their files outright. They can all be written and
reviewed
at once from node 8 §1, which now states the merged code. H1 builds first; the others build in the table's order.

**Building and verification are serial, so the table is the order of merges.** Each unit's dependencies are the only
constraint. "Alongside" means the drafts touch no file in common but the [shared lists](#shared-lists).

| # | Unit | Decisions | Depends on | Written alongside | Wave |
|---|---|---|---|---|---|
| H1 | Failure kinds, antiparallel walls, the merge filter | node 8 6, 8, 43, §1 | specs approved | H2–H8, T1, E1 | 1 |
| H2 | Cross-ring runs | node 8 12 | H1 | H1, H3–H8, T1, E1 | 1 |
| H3 | The on-wall link | node 8 19 (link), 20 | H1 | H1, H2, H4–H8, T1, E1 | 1 |
| H4 | Third fronts | node 8 13 (reading), 14–16, 19 (bearing) | H1, H3 | H1–H3, H5–H8, T1, E1 | 1 |
| H5 | Ring components | node 8 24, 25, 31–34 | H1 | H1–H4, H6–H8, T1, E1 | 1 |
| H6 | Flat rings | node 8 26–30 | H1, H5 | H1–H5, H7, H8, T1, E1 | 1 |
| H7 | The holed guard's findings | node 8 37–41 | H1 | H1–H6, H8, T1, E1 | 1 |
| H8 | Layer refusals | node 8 7 (two rows), 17 | H1, H2, H4 | H1–H7, T1, E1 | 1 |
| H9 | The whole merge | node 8 11, 13 (attaching), 18, 21 | H2, H3, H4 | H10, H11 | 2 |
| H10 | Children of several rings | node 8 22, 23 | H5, H6 | H9, H11 | 2 |
| H11 | The guard in the pipeline | node 8 35, 36 | H7 | H9, H10 | 2 |
| H12 | The layer of several rings | node 8 3, 5, 7 (layer rows), 10 | H8, H9, H10 | H11 | 3 |
| H13 | The driver's branch | node 8 4, 48; proof 15 | H11, H12, [Q1](#questions) | none | 3 |
| H14 | Parity's holed half | proof 20, 21 | H13 | H15 | 4 |
| H15 | The corpus's holed suites | proof 8–19, 25, over the corpus | H13, T1, the notes of proof 11 | H14 | 4 |
| H16 | The families' suite rows | proof 8–19, over the families | H15, E2 | none | 5 |
| T1 | Holed families in the case list | proof 1, 12 | nothing | H1–H8, E1 | 1 |
| E1 | Exporter: families and coverage | proof 1–7 | nothing to write | H1–H8, T1 | [below](#the-exporter-work) |
| E2 | Exporter: the run and the data | proof 1–7 | E1, T1, the runtime, the user's agreement | H9–H16 | [below](#the-exporter-work) |

**Waits on the exporter.** Only H16 reads the new data. No solver unit and no stage row reads it: stage rows are
hand-written states and the corpus's 357 holed cases, traces included, are committed (proof 4). Scan 2072's stage row
takes the test's literal numbers, not a record.

**Waits the proof lists that are now met.** `feature/single-loop-vectors` has merged (`tools/oracle/solve_*.mjs` are on
the branch), as have node 7's units 1 to 23, the parity check and the `gate` operation, and node 7's specs read
`completed`.
What still stands of proof 24: the notes of proof 11 (the data's size is agreed, SSC.D535). Node 1's gate is no
longer a wait: the node closes on a Linux `verify all` (SSC.D617).

**The tally still holds at the pin.** I re-counted proof's table from `tests/oracle/cases/` *(measured, by text search,
at
`ee5865a`, after the corpus moved to `6ae0121`)*: 29 refused (28 jittered, and A′ at 1e10), 7 blocked by the guard (2
topology, 5 planarity), 5 with a self-loop alone, 30 with a causality violation alone (29 translated, and A′ s0), none
with `simultaneous_across_rings`, `holed_equal_time_violation` or `holed_time_order_violation`.

**Widely included headers.**

| Header | Edited by | Included by |
|---|---|---|
| [step_failure.h](../../solver/src/step_failure.h) | H1 only | nearly every node 7 source, so get the 21 names right at H1's review |
| [fusion_probe.h](../../solver/src/fusion_probe.h) | H4, H5, H6, H7, one line each | every probed source |
| [whole_events.h](../../solver/src/whole_events.h) | H1 (one declaration), H9 | `layer_resolution.h`, and through it the layer |
| [layer_links.h](../../solver/src/layer_links.h) | H3 | the layer's sources |
| [solve_summary.h](../../solver/src/solve_summary.h) | H11 | `solve_pipeline.cpp` and the pipeline's rows |
| [test_manifest.txt](../../tests/test_manifest.txt) | every unit | a configure dependency, so every unit reconfigures |

**Merge candidates,** if a verify cycle costs more than a unit's size: H2 into H9, H3 into H4, H7 with H11, and H8 into
H12.
That leaves the solver at nine units rather than thirteen, and gives up H8's parallel review.

## Rules for every unit

- **Node 8 42 to 45 and node 7 44 to 51 bind every unit.** Upstream's operations and order, every sort `sort_stably`
  with
  `compare(a, b) < 0`, insertion order for every keyed collection, no predicate computing on a double in a standard
  algorithm, at most four parameters, every loop bounded and none recursive.
- **Two near-twins are never consolidated** (seam S23, as node 7's rules had it):
  [is_degenerate_ring](../../solver/src/loop_relations.h) tests `abs(area) < bar`, and `measure_ring_area` tests
  `!(abs(area) > bar)`, which differ at the bar and on NaN (node 8 25). Causality's antiparallel test is written with
  `compute_hypotenuse_slow`, and `are_walls_antiparallel` with `are_directions_same` (node 8 43). An LE.R8 finding that
  merges
  either pair changes bits and is rebutted under LE.R7 and LE.R9.
- **A refusal returns its `step_failure_kind` and pushes nothing.** The one push stands in `add_step_failure` in
  [step_driver.cpp](../../solver/src/step_driver.cpp) (node 8 6). The detail is the kind's one sentence, and no number
  is
  formatted (node 8 8).
- **Stage rows call the private headers with exact hand-written states** (proof 14, CT.R1). Each feature has
  `tests/solve_stages_<feature>_tests.cpp`, or several such files whose middle word names the part, and
  `tests/solve_stages_<feature>_pun_checks.cpp`. Rows are `skeleton.solve_stages.<feature>.<row>`.
- **A raising unit's failure row holds only that its own call changed nothing.** The row that shows what its callers
  changed before it, as node 8 7's table states, is the caller's unit: H12's for the layer's rows and H13's for the
  driver's,
  as node 7's Q12 assumed.
- **A test file's name keeps its `solve_stages_` prefix.** `tests/` comes before `solver/src` on the tests' include
  path, so
  a `tests/ring_components.h` would shadow the library's.
- **Parallel writers can collide on helper names**, since CPS.R72 gives every helper external linkage in `detail` and
  every
  library source is one translation unit in the smoke and the probe. Search `solver/src` before adding a name, and reuse
  what is there. Below, each unit names what it must use, and these are its known hazards:

  | Don't hand-roll | Use | Why it would be tempting |
  |---|---|---|
  | A filter for merge events | `is_merge_event`, declared in `whole_events.h` by H1 | it is undeclared in `whole_events.cpp` today, and H8 needs it |
  | A split filter | `is_split_event` in [collision.h](../../solver/src/collision.h) | H4 and H8 read splits |
  | A comparison of arrivals at window zero | `compare_by_arrival` in [arrivals.h](../../solver/src/arrivals.h) | node 8 22 writes it out as `compare_arrivals` at zero |
  | Runs and gaps | `find_contiguous_runs`, `make_merge_gaps` and `bear_gaps` in [vertex_event.h](../../solver/src/vertex_event.h) | H2, H4 and H9 all read runs |
  | A member test | `contains_value` in [membership.h](../../solver/src/membership.h) | six sites already share it |
  | The unaccepted members | `find_unaccepted` in [unaccepted_edges.h](../../solver/src/unaccepted_edges.h) | H9's arrivals |
  | A wavefront vertex | `make_vertex_at_offset` in [split_validation.h](../../solver/src/split_validation.h), with `make_birth_arrival` and `get_time` | H5 alone writes `find_wavefront_vertex`, and H6 calls it |
  | A ring's polygon or area | `find_ring_polygon` and `measure_ring_area` in `ring_components.h` | H6's candidates and H5's classes read one definition (upstream's comment says so) |
  | Antiparallel walls | `are_walls_antiparallel` in [wall_time.h](../../solver/src/wall_time.h) | H4 and H6 both test it |
  | Grouping children | `order_child_steps` in [layer_children.h](../../solver/src/layer_children.h) over `child_group` | H10 |
  | Rings of a set | `find_rings_among` in [wavefront_links.h](../../solver/src/wavefront_links.h) | H10 |
  | A node at a seed | `find_or_add_node` in [graph_edits.h](../../solver/src/graph_edits.h) | H6 |
  | A test's holed boundary | `make_holed_boundary`, `make_boundary` and `make_holed_quad_boundary` in [solve_stages_checks.h](../../tests/solve_stages_checks.h) | every stage row |
  | A test's rings and merges | `make_rings`, `make_origin_merge`, `expect_live` and `expect_retired` in [solve_stages_merge_states.h](../../tests/solve_stages_merge_states.h) | H2, H4, H8, H9 |
  | A test's links | `set_links` in [solve_stages_link_states.h](../../tests/solve_stages_link_states.h) | H3, H5, H6, H10 |

### Shared lists

- **Each new source joins** [solver/CMakeLists.txt](../../solver/CMakeLists.txt),
  [unity_smoke.cpp](../../tests/smoke/unity_smoke.cpp) and [numeric_unity.cpp](../../tests/probes/numeric_unity.cpp);
  configuring
  fails where a library source is missing from either. Each source opens with `fp_guard.h` and closes with
  `fp_guard_end.h`.
- **A source whose own code does floating-point arithmetic adds a probe** to
  [fusion_probe.h](../../solver/src/fusion_probe.h)
  and joins it in `is_fp_environment_supported` in [fp_environment.cpp](../../solver/src/fp_environment.cpp):
  `third_fronts`
  (H4), `ring_components` (H5), `flat_rings` (H6) and `holed_guard` (H7). `cross_ring_runs`, `layer_refusals` and
  `ring_children` compare and call only. **Those four change the environment check, so verification 4 closes them on
  `verify all`**; the lead says so in the verifier's brief.
- **Each new test file joins** [tests/CMakeLists.txt](../../tests/CMakeLists.txt), and each feature's rows
  [solve_stages_rows.h](../../tests/solve_stages_rows.h), [solve_stages_tests.cpp](../../tests/solve_stages_tests.cpp)
  and the
  manifest. These are conflicts of one line each, and whoever merges second resolves them.

---

## Unit H1: Failure kinds, antiparallel walls, the merge filter

1. **Delivers** node 8 §1's 21 enumerators and their rows, `are_walls_antiparallel`, and `is_merge_event` declared.
   - Decisions: node 8 6 and 8, whose `simultaneous_across_rings` and `multi_ring_step_refused` columns are fixed here;
     43.
   - The array in `step_failure.cpp` grows from 11 rows to 32. Its static_asserts require every sentence distinct.
   - Upstream: the reasons of `refuseStep`'s sites, as kinds (SSC.D328's question 1); `wall-time.ts`
     `wallsAreAntiparallel`.
2. **Files.** [step_failure.h](../../solver/src/step_failure.h), [step_failure.cpp](../../solver/src/step_failure.cpp),
   [wall_time.h](../../solver/src/wall_time.h), [wall_time.cpp](../../solver/src/wall_time.cpp),
   [whole_events.h](../../solver/src/whole_events.h) (the one declaration). New `tests/solve_stages_refusals_tests.cpp`
   and
   `tests/solve_stages_refusals_pun_checks.cpp`. Edits
   [solve_stages_driver_step_tests.cpp](../../tests/solve_stages_driver_step_tests.cpp)'s
   `check_several_rings_is_node_7s_only_refusal`, which no longer holds, and adds to
   [solve_stages_wall_time_tests.cpp](../../tests/solve_stages_wall_time_tests.cpp).
3. **Uses.** Node 5's `are_directions_same` and `negate`; [edge_queries.h](../../solver/src/edge_queries.h)'s
   `get_wall_basis`.
4. **Depends on** the specs' approval. **Written alongside** every first-wave unit, which write against §1's names.
5. **Stage rows** (`refusals`, and `wall_time`):
   - each kind's diagnostic: `multi_ring_step_refused` for the 17, `simultaneous_across_rings` for the 4, and none for
     node 7's
     others but `several_rings`;
   - one distinct sentence per kind;
   - `are_walls_antiparallel` true and false, on the angular resolution's two sides, and on `are_directions_same`'s form
     (43).
6. **Questions:** none.

## Unit H2: Cross-ring runs

1. **Delivers** `find_cross_ring_runs`. Decision: node 8 12. Upstream: `vertex-event.ts` `crossRingRuns`.
2. **Files.** [cross_ring_runs.h](../../solver/src/cross_ring_runs.h) gains the declaration. New
   `solver/src/cross_ring_runs.cpp`,
   `tests/solve_stages_cross_rings_runs_tests.cpp` and `tests/solve_stages_cross_rings_pun_checks.cpp`.
3. **Uses** `find_contiguous_runs` and `contains_value`. Note `find_contiguous_runs` returns one run of the whole ring
   where
   every member lies in it, which is what the whole-ring refusal reads.
4. **Depends on** H1's build only. **Written alongside** every first-wave unit.
5. **Stage rows** (`cross_rings`), as proof 14 lists: one run each of two rings; two runs on one ring with a third;
   three
   rings; a whole-ring run; a merge on one ring or on none; the run on the first touched ring first.
6. **Questions:** none.

## Unit H3: The on-wall link

1. **Delivers** `wall_cut` and `link_merge_gap_on_wall`. Decisions: node 8 19's link half and 20. Upstream:
   `layer-links.ts`
   `linkMergeGapOnWall`.
2. **Files.** [layer_links.h](../../solver/src/layer_links.h), [layer_links.cpp](../../solver/src/layer_links.cpp). New
   `tests/solve_stages_third_fronts_link_tests.cpp`.
3. **Uses** `find_ring_through` in [layer_link_slots.h](../../solver/src/layer_link_slots.h) for the union of the two
   rings,
   and `layer_links.cpp`'s own `read_bracket`, `find_struck_piece`, `cut_segment` and `record_successors`.
   - **One file-local change, which the seam did not foresee.** `find_struck_piece`, `collect_pieces`, `choose_piece`
     and
     `cut_site` take a `split_strike`, which holds an instigator, and an on-wall cut has none. Those helpers read its
     `segment`
     and `position` alone (only `link_split` reads `instigator`, line 120), so the unit narrows them to those two rather
     than
     plant an arrival as an instigator (LE.R10). The declared `split_strike` and `link_split` stay.
   - Both successors are recorded, one on each arrival, by `record_successors`: upstream's comment says one of them
     fails 22
     of 51 grid layouts.
4. **Depends on** H1's build only. **Written alongside** every first-wave unit; it alone of them edits `layer_links`.
5. **Stage rows** (`third_fronts`): the cut's link order on rings of two and of four; the piece chosen by the union of
   two
   rings (20); both successors recorded; the cut recorded as a split's is.
6. **Questions:** none.

## Unit H4: Third fronts

1. **Delivers** `wall_meeting`, `meets_third_front`, `find_facing_gap`, `find_third_front` and `bear_merge_on_wall`.
   - Decisions: node 8 13's reading, 14, 15, 16 with its worked example on E′, and 19's bearing half.
   - Upstream: `whole-events.ts` `meetsThirdFront`, `thirdFrontOf`, `runsOf`; `vertex-event.ts` `gapDirection`,
     `wallFacingGap`,
     `bisectionsForMergeOnWall`.
   - `attach_third_fronts` is H9's, in `whole_events`. `find_third_front` returns a `third_front` with no `cut` where
     the
     meeting stays refused, and the reason is lost by design (node 8 8).
2. **Files.** [third_fronts.h](../../solver/src/third_fronts.h) gains the declarations and `wall_meeting`. New
   `solver/src/third_fronts.cpp` (probed: it computes Cramer's direction),
   `tests/solve_stages_third_fronts_{attach,bear,facing,find,link}_tests.cpp`,
   `tests/solve_stages_third_fronts_pun_checks.cpp`.
3. **Uses** `are_walls_antiparallel` (H1), `link_merge_gap_on_wall` (H3), `find_contiguous_runs`, `make_merge_gaps`,
   `bear_gaps`,
   `is_split_event`, `compare_edge_ids`, `sort_stably`, `contains_value`; node 5's `rotate_clockwise_90`, `cross`,
   `dot`,
   `scale`, `size_of_vector` and `are_directions_same`; `get_wall_basis` and `get_weight`.
4. **Depends on** H1 and H3 to build. **Written alongside** every first-wave unit. It keeps `find_third_front`'s
   `merge_placement` parameter, so it needs no `whole_events` edit.
5. **Stage rows** (`third_fronts`):
   - decision 16's worked gaps: cosine -1 faces, and +1 is clear;
   - one facing, none, two, a grazing gap that refuses at once, and unequal weights between same-facing parallel walls;
   - the cosine at both bars and on NaN, with `_nan`, where NaN is clear;
   - splits on two walls; a ring placement that is its whole ring; the runs read over every member, accepted or not;
   - `bear_merge_on_wall` bears the clear gaps first, then the two at the merge's position, not the node's.
6. **Questions:** none.

## Unit H5: Ring components

1. **Delivers** all of `ring_components.h`: `layer_time`, `newborn_ids`, `layer_reading`, `measured_ring` (§1's
   `ring_area` renamed by SSC.D562), `ring_component`, `find_wavefront_vertex`, `find_ring_polygon`, `measure_ring_area`
   and `find_ring_components`.
   - Decisions: node 8 24, 25, 31 to 34, and the four kinds of 7's last row.
   - Upstream: all of `ring-components.ts`; `solver-context.ts` `wavefrontVertexAt`.
2. **Files.** New `solver/src/ring_components.{h,cpp}` (probed), `tests/solve_stages_components_tests.cpp`,
   `tests/solve_stages_components_pun_checks.cpp`.
3. **Uses** `make_vertex_at_offset`, `make_birth_arrival`, `get_time`, `get_clockwise_parent`, `get_wall_basis`,
   `get_weight`,
   `get_source_position`; node 5's `compute_signed_area`, `compute_ring_perimeter`, `compute_degenerate_area_bar`,
   `find_first_crossing`, `is_point_in_polygon` and `compute_distance_to_segment`.
4. **Depends on** H1. **Written alongside** every first-wave unit. **H6 and H10 read its types, so its header is right
   from its
   review.**
5. **Stage rows** (`components`):
   - a bisector born in the layer at its source, an older one at its vertex, and one of antiparallel parents at its
     source (24);
   - the area at the bar and on NaN, with `_nan`, both degenerate (25);
   - a ring of two unclassified (31);
   - `ring_crosses_itself` before `ring_without_area`, ring by ring (32);
   - outer on negative area, inner otherwise (32);
   - the witness; `witness_beside_outer_ring` at the first outer so placed; the least `abs(area)` and the first on a
     tie;
     `witness_in_no_outer_ring` (33);
   - the components' order, corridors among them (34).
6. **Questions:** none.

## Unit H6: Flat rings

1. **Delivers** all of `flat_rings.h`. Decisions: node 8 26 to 30, the twelve `flat_` kinds, and 9's `accepted_parent`
   and
   `non_finite_node`. Upstream: all of `flat-rings.ts`, 427 lines, the largest section of the node. **If a reviewer
   can't read it in
   one sitting, cut it at `find_flat_ring_plan`, with `close_flat_rings` second.**
2. **Files.** New `solver/src/flat_rings.{h,cpp}` (probed), `tests/solve_stages_flat_rings_tests.cpp`,
   `tests/solve_stages_flat_rings_pun_checks.cpp`.
3. **Uses** `measure_ring_area`, `find_ring_polygon`, `layer_reading` (H5); `are_walls_antiparallel` (H1);
   `inward_distance_from_wall`;
   `find_or_add_node`, `terminate_edges_at_point`, `accept_edges`, `retire_bisectors`, `bear_bisector`;
   `flat_stretch_bar_floors` in [tolerance_constants.h](../../solver/src/tolerance_constants.h); node 5's
   `intersect_segments`,
   `is_endpoint_touch`, `is_sine_below`, `are_directions_same`, `size_of_vector`, `subtract`, `cross` and `dot`.
   - `flat_stretch` is written with designated initialisers, and `ridges` has its own type (SSC.D327).
4. **Depends on** H1 and H5. **Written alongside** every first-wave unit.
5. **Stage rows** (`flat_rings`), each on upstream's hand-built rings:
   - the base ring that passes, and a ring of one node (27);
   - each of the twelve clauses, each over every item before the next;
   - the front's offset and the stretch bar each at its bar and on NaN, with `_nan` (28);
   - `close_flat_rings`: no ring closed where any candidate fails (26), the culling, the ridges, members accepted before
     ridges
     then retired (30), and `accepted_parent` from a ridge and `non_finite_node` from a node (9).
6. **Questions:** none.

## Unit H7: The holed guard's findings

1. **Delivers** `wall_reading`, `measure_gap_on_faster_wall` and `find_holed_violations`. Decisions: node 8 37 to 41.
   Upstream: all
   of `holed-guard.ts`; `wall-time.ts` `gapOnFasterWall`. Upstream's factor of 1 is taken nowhere (35), and the node and
   edge
   readings carry no product by it.
2. **Files.** New `solver/src/holed_guard.{h,cpp}` (probed), `tests/solve_stages_holed_guard_tests.cpp`,
   `tests/solve_stages_holed_guard_pun_checks.cpp`.
3. **Uses** `distance_to_wall_line`, `get_weight`, `make_diagnostic` in
   [diagnostic_construction.h](../../solver/src/diagnostic_construction.h) and `compute_hypotenuse_slow` in
   [hypotenuse.h](../../solver/src/hypotenuse.h). The five holed `diagnostic_kind`s are public already. The test-side
   [solve_arcs.h](../../tests/solve_arcs.h) and `find_connectivity_breaches` do a like job on the arcs, and **are not a
   model**:
   the guard's keyed collections are in first-seen order, and it counts components and cycle rank by its own union (45).
4. **Depends on** H1's build only. It reads only a `graph`, so it is the most independent unit of the node.
5. **Stage rows** (`holed_guard`): each finding on a hand-built graph, equal time and time order among them, which no
   corpus
   case reports *(measured)*; the order of the findings (38); a source with no target counting (DIFF-32, 40); the gaps
   at the
   floor and on NaN; decision 39's worked example both ways; an arc's two wall pairs. **Scan 2072's row needs a solve,
   so it is H13's.**
6. **Questions:** none.

## Unit H8: Layer refusals

1. **Delivers** `find_whole_layer_refusal` and `find_pairwise_layer_refusal`. Decisions: node 8 17 and 9's
   `unanchored_merge`, and the two
   `refuseUnsettledLayer` rows of 7. Upstream: `whole-events.ts` `wholeLayerRefusal`, `pairwiseLayerRefusal`.
2. **Files.** New `solver/src/layer_refusals.{h,cpp}`, `tests/solve_stages_layer_refusals_tests.cpp`,
   `tests/solve_stages_layer_refusals_pun_checks.cpp`.
3. **Uses** `cluster_merges`, `do_merges_share_an_edge` in [coincident_events.h](../../solver/src/coincident_events.h),
   `is_merge_event` (H1), `find_cross_ring_runs` (H2) and `meets_third_front` (H4).
   - **A trap for a careful port:** in both ring tests every bisector on no ring counts as on one and the same ring
     (17), as
     upstream's absent map entries compare equal, so an `optional` compares as upstream's does and a sentinel per
     bisector does not.
4. **Depends on** H1, H2 and H4. **Written alongside** every first-wave unit.
5. **Stage rows** (`layer_refusals`): a whole layer by its first merge whose third front has no cut; a pairwise layer by
   each of its
   three reasons, in order; each of both ring tests with a bisector on no ring; `unanchored_merge` passed through.
6. **Questions:** none.

## Unit H9: The whole merge

1. **Delivers** `find_whole_events`' cross placement, `attach_third_fronts`, and `bear_whole_merge`'s on-wall and cross
   alternatives, with the plain return §1 gives it.
   - Decisions: node 8 11, 13's attaching, 18 and 21. Upstream: `asWholeEvents`' cross path, `withThirdFronts`,
     `bisectionsOfWholeMerge`.
   - The cross alternative replaces the `several_rings` stand-in of SSC.D393. That was the function's one failure, so
     `step_result` goes (node 8 §1), and `resolve_whole_merge`'s `return` still compiles. The one retire after the
     dispatch stays.
   - `whole_events.h`'s comment that the caller "guarantees a step of a single ring" goes.
2. **Files.** [whole_events.h](../../solver/src/whole_events.h), [whole_events.cpp](../../solver/src/whole_events.cpp).
   New
   `tests/solve_stages_cross_rings_whole_tests.cpp`. Edits
   [solve_stages_merges_whole_tests.cpp](../../tests/solve_stages_merges_whole_tests.cpp), whose row
   `check_bear_whole_cross_ring_placement_is_refused_and_changes_nothing` is retired, and whose `expect_born` reads the
   new return.
3. **Uses** `find_cross_ring_runs` (H2), `find_third_front` and `bear_merge_on_wall` (H4), `make_merge_gaps` and
   `bear_gaps`.
4. **Depends on** H2, H3 and H4. **Written alongside** H10, H11.
5. **Stage rows** (`cross_rings`, `third_fronts`): placement's precedence (ring first in order, else cross, else not
   whole); the
   bearing's precedence (18); one gap per run, from runs read at the layer's start (21); the third front attached only
   on several
   rings, and read before any event resolves (13).
6. **Questions:** none.

## Unit H10: Children of several rings

1. **Delivers** `find_layer_time` and `close_rings_into_children`. Decisions: node 8 9's `no_final_event`, 22, 23.
   Upstream:
   `childrenOfSeveralRings`,
   `componentsAsChildren`.
2. **Files.** New `solver/src/ring_children.{h,cpp}`, `tests/solve_stages_ring_children_tests.cpp`,
   `tests/solve_stages_ring_children_pun_checks.cpp`, `tests/solve_stages_wound_rings.{h,cpp}`.
   [step_failure.h](../../solver/src/step_failure.h) and [step_failure.cpp](../../solver/src/step_failure.cpp) gain
   `no_final_event`, with rows in [solve_stages_refusals_tests.cpp](../../tests/solve_stages_refusals_tests.cpp)
   (SSC.D569). [membership.h](../../solver/src/membership.h) gains `find_values_outside`, which
   [layer_births.cpp](../../solver/src/layer_births.cpp) also takes.
   [solve_stages_flat_ring_states.h](../../tests/solve_stages_flat_ring_states.h) gains `make_base_state`, and
   [solve_stages_components_tests.cpp](../../tests/solve_stages_components_tests.cpp) moves to the new test pair.
3. **Uses** `compare_by_arrival` and `get_time`; `find_rings_among`; `close_flat_rings` (H6); `find_ring_components`
   (H5);
   `order_child_steps` over `child_group`. A ring's polygon and its time reach H5 and H6 as one `layer_reading`.
4. **Depends on** H5 and H6. **Written alongside** H9, H11.
5. **Stage rows** (`ring_children`): the time by the earliest, the first kept on a tie (22); the rings read once before
   any closes;
   closed ids out of the outgoing list; each group's outer then inner rings, in outgoing order; `flat_` and component
   failures
   pass through, with the rings as each kind's row states.
6. **Questions:** none.

## Unit H11: The guard in the pipeline

1. **Delivers** the guard's call and push. Decisions: node 8 35, 36. Upstream: `verifySolvedGraph`'s holed branch,
   `summarise`'s push.
   - `solve_prepared` calls `find_violations_if_holed(state.graph, prepared.perceptual_floor)` after `drive_steps` and
     before
     `denormalise_graph`, on more than one loop.
   - `gather_diagnostics` pushes the findings after `unresolved_edges`, where nothing yet blocks and an interior edge
     exists.
     `is_complete` already reads after it. I read this into §1 as `solve_reports` gaining one more field, in the form of
     its others:

     ```cpp
     using holed_reports = strong_value<struct holed_reports_tag, std::vector<diagnostic>>; // solve_summary.h
     ```
   - **It lands with no change of output**: until H13 every holed solve ends with a blocking refusal, so nothing is
     pushed.
2. **Files.** [solve_pipeline.cpp](../../solver/src/solve_pipeline.cpp),
   [solve_summary.h](../../solver/src/solve_summary.h),
   [solve_summary.cpp](../../solver/src/solve_summary.cpp), [holed_guard.h](../../solver/src/holed_guard.h),
   [holed_guard.cpp](../../solver/src/holed_guard.cpp),
   [solve_stages_holed_guard_pun_checks.cpp](../../tests/solve_stages_holed_guard_pun_checks.cpp), rows in
   [solve_stages_holed_guard_pipeline_tests.cpp](../../tests/solve_stages_holed_guard_pipeline_tests.cpp) and
   [solve_stages_summary_tests.cpp](../../tests/solve_stages_summary_tests.cpp), and the crossing states they share in
   [solve_stages_holed_guard_states.h](../../tests/solve_stages_holed_guard_states.h).
3. **Uses** H7's function; `is_blocking`.
4. **Depends on** H7. **Written alongside** H9, H10, H12.
5. **Stage rows** (`holed_guard`): no guard on one loop; nothing pushed beside a blocker or with no interior edge; the
   push after
   `unresolved_edges`; `complete` read after it; the graph unchanged.
6. **Questions:** none.

## Unit H12: The layer of several rings

1. **Delivers** the several-ring phases. Decisions: node 8 3, 5, 7's layer rows, 10, and the calls of 13 and 17.
   - `climb_ladder_for_layer` takes the rings and refuses as `no_event_across_rings` before the first rung.
   - `resolve_layer_events` calls `attach_third_fronts` on more than one ring where the resolution is whole.
   - A new phase, upstream's `refuseUnsettledLayer`, is a named call between resolution and resolving in `handle_layer`.
   - `find_layer_children` branches on the rings and takes a `solver_state&`, as closing a flat ring writes.
   - `layer.h`'s precondition that `rings` is one ring goes.
2. **Files.** [layer.h](../../solver/src/layer.h), [layer.cpp](../../solver/src/layer.cpp),
   [layer_resolution.h](../../solver/src/layer_resolution.h),
   [layer_resolution.cpp](../../solver/src/layer_resolution.cpp). New
   `tests/solve_stages_layer_refusals_step_tests.cpp`, and rows in
   [solve_stages_layer_tests.cpp](../../tests/solve_stages_layer_tests.cpp).
3. **Uses** H8's two functions, H9's `attach_third_fronts` and H10's `close_rings_into_children`.
4. **Depends on** H8, H9, H10. `handle_layer` is callable from rows with two rings while the driver still refuses them,
   so this merges
   before H13. **Written alongside** H11.
5. **Stage rows** (`layer_refusals`, `ring_children`): **the rows of node 8 7's table**, each with exactly the state
   changed before it
   and nothing after: the memo alone for the ladder and the unsettled-layer rows; the layer resolved, births borne and
   settled with
   no ring closed for the flat rows; and that with every flat ring closed for the component rows. A hand-written join
   and divide through
   `handle_layer`. That `attach_third_fronts` runs on several rings and not on one, since the condition stands at this
   unit's call (SSC.D573).
6. **Questions:** none.

## Unit H13: The driver's branch

1. **Delivers** the landing of node 8, the one unit that changes what a caller sees. Decisions: node 8 4, 48; proof 15,
   25.
   - `dispatch_step`: a step of several rings with a ring under three is `several_rings`; any other step of several
     rings goes to
     `handle_layer`, never to the pair or the triangle.
   - `several_rings`' sentence stops saying the solver does not yet take several rings.
   - The changelog's one line under `### Output changes`, citing the spec's approval. The version stays `0.1.0-dev`.
2. **Files.** [step_driver.cpp](../../solver/src/step_driver.cpp),
   [step_failure.cpp](../../solver/src/step_failure.cpp),
   [CHANGELOG.md](../../solver/CHANGELOG.md). Every test that says otherwise *(found by search; the closing run finds
   any other)*:
   - delete [single_loop_several_rings_rows.cpp](../../tests/single_loop_several_rings_rows.cpp), its line in
     [tests/CMakeLists.txt](../../tests/CMakeLists.txt), its declaration in
     [single_loop_rows.h](../../tests/single_loop_rows.h) and
     call in [single_loop_tests.cpp](../../tests/single_loop_tests.cpp), and its 21 manifest lines (proof 15);
   - [solve_stages_driver_tests.cpp](../../tests/solve_stages_driver_tests.cpp) lines 128 to 140;
   - [solve_stages_driver_step_tests.cpp](../../tests/solve_stages_driver_step_tests.cpp)'s `several_rings` rows, which
     a state with a
     ring under three keeps (seam S11);
   - [solve_stages_pipeline_tests.cpp](../../tests/solve_stages_pipeline_tests.cpp)'s
     `holed_input_is_refused_at_its_first_step` and the row at line 191;
   - [solve_stages_state_tests.cpp](../../tests/solve_stages_state_tests.cpp) line 275, the sentence;
   - [canvas_checks.cpp](../../tests/viewer_check/canvas_checks.cpp)'s `find_missing_canvas_colour`, [Q1](#questions).
   New `tests/solve_stages_holed_driver_tests.cpp` and `tests/solve_stages_holed_driver_pun_checks.cpp`.
3. **Uses** `find_rings`, `handle_layer`.
4. **Depends on** H11, H12 and Q1's ruling. Nothing is written alongside. **The 357 holed rows of
   `single_loop_invariants_*` stop being
   refusals here and read real solves, so a NaN or a `-0` shows at this unit's closing run.**
5. **Stage rows** (`holed_driver`): a ring under three refused with nothing changed, and every other step of several
   rings reaching the
   layer, at two and three rings; one solve's rings read once (5); **scan 2072's time-order finding on its literal
   numbers** (proof 14), with `complete` false, which is where `solve_prepared` first shows the guard's call and
   `complete` read after the push (the gap H11's rows left).
6. **Questions:** [Q1](#questions), [Q2](#questions). A local parity run here is the first whole-solve evidence: see
   H14.

## Unit H14: Parity's holed half

1. **Delivers** proof 20 and 21: `check_case` no longer skips a holed case, `case_verdict::awaiting` goes, and the
   summary prints
   `parity <compared> equal <n> excused <n>`.
   - Its comparison of the 29 translated and 7 guard-blocked cases is the only evidence that the guard's call stands
     before `denormalise_graph` (node 8 35). No row shows it. With H13's row this closes the gap in the guard's order
     that H11's rows left, and this unit deleted the issue note that recorded it.
   - A holed case that carries a deviation mark fails parity as `case_verdict::holed_mark`, compared or not, since no
     deviation excuses it (proof 21; SSC.D646). `judge_listed_case`, beside `judge_case`, gives that verdict and
     otherwise `judge_case`'s.
2. **Files.** [tests/parity/main.cpp](../../tests/parity/main.cpp),
   [parity_verdict.h](../../tests/parity/parity_verdict.h),
   [parity_verdict.cpp](../../tests/parity/parity_verdict.cpp),
   [single_loop_parity_rows.cpp](../../tests/single_loop_parity_rows.cpp) and
   [test_manifest.txt](../../tests/test_manifest.txt).
   **Outside C++:** [test_builds.py](../../Scripts/test_builds.py)'s fake parity line, which the tooling only passes
   through, prints the new summary (SSC.D644). `CLAUDE.md`'s line "counts the holed cases as awaiting node 8" goes to
   the user.
3. **Uses** `find_case_differences`, as single-loop cases do.
4. **Depends on** H13. **Land it straight after H13**: it compares 357 committed cases bit for bit, with no new data,
   and any difference
   is a porting bug (proof 21) that the suites would otherwise name one row at a time. Families join by the index when
   E2 lands.
5. **Stage rows:** [single_loop_parity_rows.cpp](../../tests/single_loop_parity_rows.cpp) holds `judge_case`, which
   doesn't change, now through `judge_listed_case`, and gains `holed_marked_differs` and `holed_marked_equal`: a holed
   case marked with a deviation on a deviation row fails, differing or not (SSC.D646).
6. **Questions:** none.

## Unit H15: The corpus's holed suites

1. **Delivers** the corpus's rows of proof 12 and the notes' rows of 16. The figures to expect are *(inferred)*: 315
   step rows (proof 10)
   and 42 named reds (proof 11), and **a case recorded clean that fails soundness lowers the first and gets a note**.
2. **Files.**
   - [solve_case_marks.cpp](../../tests/solve_case_marks.cpp), [solve_case_marks.h](../../tests/solve_case_marks.h):
     `has_step_row` and `has_soundness_row` admit holed cases. `refused_cases` lists rather than reads, and its header
     says why, so the
     29 refused cells join it or are named by rule.
   - **`has_step_row` also gates `add_demo_rows`**, so widening it grows `skeleton.single_loop_demo_*` with the holed
     rows that
     `skeleton.holed.demo` is to hold. [single_loop_demo_rows.cpp](../../tests/single_loop_demo_rows.cpp) filters
     `is_holed`.
   - New `tests/holed_tests.cpp`, `add_holed_tests` in [suites.h](../../tests/suites.h) and
     [test_main.cpp](../../tests/test_main.cpp), `tests/holed_rows.h`, and `tests/holed_<feature>_rows.cpp` for
     `refused`, `diff_07` and `demo`
     (and `invariants`, subject to [Q3](#questions)).
   - The manifest's rows and reds; the two new notes (`holed-far-translation-causality`, `holed-jitter-unsound`,
     SSC.D328) with their
     row names; the core index.
3. **Uses** `check_demo_row` and `check_step_limit_row`, **moved out of their single-loop files and declared, not
   copied** (LE.R8);
   `make_suite_name`, `make_row_name`, `solve_case`, `read_listed_case`, `solve_listed_case`, `has_diagnostic`,
   `expect_no_findings`, and
   `find_unsettled_doubles`. `find_unsoundness` needs nothing: the cycle-rank rule is merged in
   [solve_topology_invariants.h](../../tests/solve_topology_invariants.h) (seam S15).
4. **Depends on** H13, T1, and the lead having seen the notes (proof 11, CT.R12). Alongside H14.
5. **Rows:** `skeleton.solve_steps_roster.corpus.holed_*`, `skeleton.solve_steps_sweep_holed.corpus.*`, likewise
   `solve_sound_`, and
   `skeleton.holed.*`.
   - **Time is unmeasured.** `solve_steps_sweep_holed` would hold about 294 rows, each solving several times, and
     `skeleton.holed` about a
     thousand solves in one suite, against foundation 22's 270 s. Node 7 proof 16 decides what overflows: split by
     feature, limit unraised.
6. **Questions:** [Q3](#questions), [Q4](#questions).

## Unit H16: The families' suite rows

1. **Delivers** the families' rows of proof 12, 16, 18 and 19.
2. **Files.** [solve_exhibit_checks.cpp](../../tests/solve_exhibit_checks.cpp): the correct results of the
   straight-bisector five and the weighted
   three, whose `find_backward_edges` and `time_ordered_cases` are there to extend. The manifest. The notes gain their
   row names:
   [straight-bisector-collinear-walls](./ISSUE-straight-bisector-collinear-walls.md),
   [weighted-split-missed](./ISSUE-weighted-split-missed.md),
   [three-run-vertex-event-refused](./ISSUE-three-run-vertex-event-refused.md).
3. **Uses** H15's rows and marks.
4. **Depends on** E2 and H15.
5. **Rows** fall under the families' features as [solve_case_list.cpp](../../tests/solve_case_list.cpp)'s
   `find_case_feature` gives them:
   `skeleton.solve_sound_holed_exhibits.family.holed_exhibits_<name>`, and likewise `holed_specimens` and
   `holed_branches`.
6. **Questions:** [Q2](#questions), [Q4](#questions).

## Unit T1: Holed families in the case list

1. **Delivers** the shape of a holed family. Today [solve_case_list.cpp](../../tests/solve_case_list.cpp)'s
   `add_family_cases` makes every family
   but `unwound` a `single_loop`, so E2's data would register single-loop step and soundness rows, missing from the
   manifest, and
   fail. The family's name gives the shape, and `is_holed` knows it.
2. **Files.** [solve_case_list.cpp](../../tests/solve_case_list.cpp),
   [solve_case_list.h](../../tests/solve_case_list.h).
3. **Uses** the existing `case_shape`.
4. **Depends on** nothing, and changes no row while no holed family exists. **Written alongside** the first wave.
5. **Rows:** none of its own, beyond a planted index row if the reviewer asks for one.
6. **Questions:** none.

---

## The exporter work

New oracle data for holed cases. The runtime is a separate piece of work, moving under
SSC.D528: **neither E unit changes [pins.mjs](../../tools/oracle/pins.mjs) or provisions anything**, and `Scripts/` is
treated as moving.

**E1, families and coverage: can be written now.**

1. **Delivers** proof 1 to 5 as code.
2. **Files.**
   - New `tools/oracle/solve_holed_families.mjs`: `HOLED_EXHIBITS` (10) and `HOLED_SPECIMENS` (17), their numbers
     literal. The issue notes hold
     the exhibits ([seed 10 and K2](./ISSUE-straight-bisector-collinear-walls.md), [fuzz 199, 800,
     139](./ISSUE-weighted-split-missed.md),
     [grids 523, 1977](./ISSUE-three-run-vertex-event-refused.md)); upstream's `holed-flat-and-third-front.test.ts`,
     `holed-simultaneous-rings.test.ts` and
     `holed-guard.test.ts` hold the specimens. The six moved ones use upstream's test expressions (SSC.D328's question
     3).
   - [solve_corpus.mjs](../../tools/oracle/solve_corpus.mjs): `gatherSolveCases` takes the families, and a new reader of
     the corpus's holed cases
     stands beside `corpusSingleLoopCases`.
   - [solve_proof.mjs](../../tools/oracle/solve_proof.mjs): coverage runs over those too.
   - [solve_unreached.mjs](../../tools/oracle/solve_unreached.mjs): `SOLVER_FILES` gains `flat-rings`, `ring-components`
     and `holed-guard`, and the "node 8 owns
     the paths" group becomes reached or `stage_test` entries.
   - [solve_branches.mjs](../../tools/oracle/solve_branches.mjs): `holed_branches`, the fewest further inputs, found by
     running.
   - [oracle_solve.test.mjs](../../tools/oracle/oracle_solve.test.mjs): the families' numbers.
3. **Citations bind both ways.** A `stage_test` entry cites a row by name, and `gate`'s `cited_rows` stage finds it in
   the manifest
   ([gate_runs.py](../../Scripts/gate_runs.py) today). Blocks that no case reaches are known only by running, so E
   reports them and the lead adds the
   row to the owning unit, H1 to H13. Only `gate` reads this, so it doesn't hold E2 back.
4. **A risk to measure on first run:** `assertNoBreachInACompleteSolve` in
   [solve_coverage.mjs](../../tools/oracle/solve_coverage.mjs) fails the export where a
   complete solve breaches upstream's `checkWavefront`. Single-loop cases have passed it. Holed ones have never been
   read by it *(unmeasured)*.

**E2, the run and the data: waits.**

1. **Delivers** `tests/oracle/solve/holed_exhibits/`, `holed_specimens/`, `holed_branches/`, and the index;
   `committed_solve_count` in
   [oracle_reader_solve_index_tests.cpp](../../tests/oracle_reader_solve_index_tests.cpp) moves from 136; its manifest
   rows, and the invariants rows of
   [Q3](#questions).
2. **Waits on**
   - **the runtime:** SSC.D528's work following the Linux port's merge, an export here matching `tests/oracle` byte for
     byte but for its runtime line. Until that
     difference is understood, export runs on Windows and the data returns by bundle;
   - its agreed size, about 0.3 MB, over 3 MB returning to the user (proof 6, SSC.D535);
   - T1, in the same merge or before.
3. **Doesn't wait on** any solver unit: upstream computes every expectation.

---

## What node 8's specs got stale, against the code

**Corrected, as plain names (`Notes/core/holed-solver-decisions.md` §1, and `holed-solver-proof-decisions.md` §1).**

| Was | Is |
|---|---|
| the bodies of `advance_steps`, `handle_layer`, `solve_observed` | `dispatch_step`, `handle_layer` with `climb_ladder_for_layer`, `resolve_layer_events` in `layer_resolution.cpp`, `solve_prepared`, and `solve_summary.{h,cpp}` |
| `find_or_add_node(solver_state&, vector2)`, assumed | `find_or_add_node(graph&, vector2)`, merged |
| `merge_run` in `vertex_event.h` | `merge_types.h`, with `merge_gap` |
| `cross_ring_runs` and `third_fronts` new, each `{h,cpp}` | headers merged holding types; `.cpp` new |
| the step failure table gains a third column | it has it; `find_refusal_diagnostic` and the push are merged |
| "assumes" on seams S2, S3, S7, S9, S17, S19; §1 "to confirm against units 15 to 18" | each states the merged form |
| events n of 54 to 82 in `single-loop-events` | the layer and terminal specs, same numbers |
| `bear_whole_merge` | merged with `step_result`, for SSC.D393's stand-in; §1 keeps the plain return, marked `was:` |
| proof §1: `<feature>_pun_checks.cpp` | `solve_stages_<feature>_pun_checks.cpp` |
| proof §1: `Scripts/dev.py` holds parity's holed half | `tests/parity/main.cpp`, `parity_verdict.h` |
| proof §1: files "feature/single-loop-vectors's", `solve_families.mjs` | merged; `solve_proof.mjs` and `oracle_solve.test.mjs` named; `solve_families.mjs` needs no change |

**Found, and not a spec's to correct.**

- `split_strike`'s instigator, under H3: S19 is met in letter, as the striker's ring comes from the caller, but the
  helpers' parameter assumes an instigator.
- `has_step_row` gating the demo's rows, under H15, and `add_family_cases`' default, under T1.
- `is_merge_event` is undeclared, under H1.
- Seams S1 to S20 all stand in the merged code as the seam report recommends, but for those above. S21 is
  [Q1](#questions).

## Questions

All are ruled: Q1 by SSC.D534, Q2 to Q4 by SSC.D532 and Q5 by SSC.D535. What follows records what was asked.

- **Q1. Which class does the frame check expect once a holed solve completes?** `find_missing_canvas_colour` in
  [canvas_checks.cpp](../../tests/viewer_check/canvas_checks.cpp) requires the `unresolved` colour, per
  [exit 6](./interactive-demo-exit-decisions.md) and SSC.D481. H13 removes it on the first holed roster case, which the
  frame check opens, so `viewer check`
  fails there, and [interactive-demo 14](./interactive-demo-decisions.md) says node 8 changes no file of node 9. Proof
  25 and SSC.D328 leave this to the user.
  **Recommend:** H13 changes the stated class to `skeleton`, and exit 6's and 14's wording follow. H13 can't close
  without it.
- **Q2. Scan 2072 isn't yet a red row.** SSC.D368 rules it red as a sound row and says to write it "when node 8 is
  implemented, or when the port's amendments
  are next touched"; proof 16's table lacks it, and proof 17 speaks only of K2 and its sibling. "Change only what the
  split requires" kept me from adding it.
  **Recommend:** add `holed_specimens_scan_2072` under `skeleton.solve_sound_holed_specimens.family.`, on
  [weighted-split-missed](./ISSUE-weighted-split-missed.md), which already names it. Upstream's test gives no case name,
  so that name is mine.
- **Q3. Proof 12's `skeleton.holed.invariants` duplicates rows that exist.** `add_invariant_rows` walks every listed
  case, so the manifest has 357 holed rows
  today under `single_loop_invariants_roster` (21) and `single_loop_invariants_sweep_holed` (336), and families join by
  themselves. **Recommend:** drop that row from proof 12
  and keep node 7's, as node 7 proof 11 already says "every case". **Alternative:** filter node 7's to single loops,
  retire the 357, and add proof 12's, for the name's sake.
- **Q4. Do note-named cases that pass have step rows?** Proof 8 gives a step row "only where no note names it". Fuzz 199
  is named by a note that calls it cured, and
  `grid_523` and `grid_1977` are named by an open note but green on their refusal (proof 18). `has_step_row` as written
  would give all three a row, as it reads known reds, not
  notes. **Recommend:** all three get one, as their bits are what upstream records and the note's defect isn't in them.
- **Q5. Is the data's size agreed?** Proof 6 and 24 wait on the user's agreement to about 0.3 MB. SSC.D369 raises the
  count to 27 cases, and I found no ruling on the size itself.
