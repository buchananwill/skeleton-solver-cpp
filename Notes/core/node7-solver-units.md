---
title: "Node 7 Solver: Implementation Units"
type: commentary
area: core
status: archived
date: 2026-12-22
---

# Node 7's solver: implementation units

This file splits node 7's C++ single-loop solver and its stage tests into units for the standing C++ team. The node's
data (`feature/single-loop-vectors`) and the demo's move are out of scope. Three short units for the proof's suites and
parity are listed at the end, because their waits were asked for. It reorders and amends no spec: what I think should
change is in the last section.

It was written read-only at `c650acc` on `feature/standalone-solver`. I read the
[single-loop](./single-loop-decisions.md) ("node 7 n"),
[events](./single-loop-events-decisions.md) ("events n") and
[proof](./single-loop-proof-decisions.md) ("proof n") specs as amended by SSC.D204 and SSC.D211, the
roadmap's node 7 and node 8 rows, and the merged `solver/`. I read the TypeScript at `206b78d9` only to see where the
logic divides: the upstream checkout's HEAD is the pin, and that directory has no diff against it. A file that exists is
given as a link, and I opened each one. A new file is given in backticks, and I opened the directory that will hold it.

## Summary

**Dispatch now:** Unit 1 (state and graph) and Unit 2 (wall time, causality and denormalisation). Unit 2 calls three of
unit 1's spec-declared readers and nothing else, so it can be written now. It builds after unit 1 merges.

**Build order.** Building and verification are serial, so this is the order of merges. Each unit lists its
dependencies, and that list is the only constraint.

| # | Unit | Spec sections | Depends on | Can be written alongside |
|---|---|---|---|---|
| 1 | State and graph | node 7 10–19, 22–24; events §1 types | nodes 5, 6 (merged) | 2, 3, 4 |
| 2 | Wall time, causality, denormalisation | node 7 33–40 | 1 | everything after 1 |
| 3 | Wavefront links | events 1–8 | 1 | 2, 4, 8 |
| 4 | Arrivals | events 16–22, 83 (first half) | 1 | 2, 3 |
| 5 | Bisectors | events 9–15; node 7 19 | 1, 3, 4 | 6, 8, 9, 10 |
| 6 | Splits | events 32–41, 83 (second half) | 1, 2, 3, 4 | 5, 8, 9, 10, 13 |
| 7 | Pair pricing and the memo | events 23–31, 75 | 1, 3, 4, 6 | 5, 8, 9, 10, 13, 14 |
| 8 | Event order | events 45–49 | 1, 4 | 3, 5, 6, 7, 10, 13, 14 |
| 9 | Coincidence | events 50–53 | 1, 4, 8 | 5, 6, 7, 10, 13, 14 |
| 10 | Terminal ladder | events 77–80, 82 | 1, 3, 4 | 5–9, 13, 14 |
| 11 | The pair | events 72–75, 81 (pair) | 1, 3, 4, 7, 10 | 8, 9, 13, 14, 15 |
| 12 | The triangle | events 76, 81 (triangle) | 11 (same file), 7, 10 | 13–15 |
| 13 | Layer links: births and gaps | events 54–57, 59, 61, 62 | 1, 3, 5 | 6–12 |
| 14 | Layer links: splits and partitions | events 58, 60, 68 (second half), 69 (arc) | 13 (same file) | 6–12, 15 |
| 15 | Merges: vertex and whole events | events 64, 59 (merge order) | 1, 3, 9, 13 | 10–12, 14, 16, 17 |
| 16 | Layer events and collision handling | events 42–44, 66–68 | 7, 13, 14 | 15, 17 |
| 17 | Births and children | events 68–71 | 5, 13, 14 | 15, 16 |
| 18 | The layer | events 63–65, 81 (layer) | 8, 9, 10, 15, 16, 17 | 19 |
| 19 | The driver | node 7 4, 20–21, 25–32 | 3, 11, 12, 18 | 20 |
| 20 | Pipeline and public solves | node 7 4–9, 12, 41–43, 52 | 2, 5, 19 | 21 |
| 21 | Suite support (proof) | proof 9, 13, §1 | 20 | 22 |
| 22 | Suites and known reds (proof) | proof 7–21 | 21, the data, `demo/document` | 23 |
| 23 | Parity check (proof) | proof 22–26 | 22, the data, `demo/document` | none |

**Units waiting on in-flight work.**

- **On the data (`feature/single-loop-vectors`):** none of units 1–20, per proof 34 and SSC.D211. Units 21 (its
  `solve_index` row reads the committed index), 22 and 23 wait on it. The data waits on the stage tests in one way:
  proof 5's list of unreached blocks names "the stage test that covers it" (Q7).
- **On `demo/document` (`feature/demo-document`):** none of units 1–20. Units 22 and 23 wait on it, because proof 12, as
  amended by SSC.D204, makes `skeleton_solver_oracle::find_outcome_differences` the one outcome comparison, and that
  branch adds it. Proof 34's table does not list this wait (Q6).

**Units that touch widely included headers.** I counted each against node 7's own sources, as nothing outside the solver
includes these.

| Header | Created by | Later edited by | Included by |
|---|---|---|---|
| `solver_state.h` (which includes `wavefront_links.h` and `collision_event.h`) | 1 | none planned | every node 7 source |
| `wavefront_links.h` | 1 (structs only) | 3 (adds nine declarations) | every node 7 source, through `solver_state.h` (Q5) |
| `collision_event.h`, `arrival.h`, `wavefront_member.h`, `step_failure.h` | 1 | none | nearly every node 7 source |
| `edge_queries.h`, `graph_edits.h` | 1 | none | most event sources |
| `arrivals.h` | 4 | none | units 5–18 |
| `bisection.h` | 5 | none | `layer_links.h`, and through it units 13–18 |
| [fusion_probe.h](../../solver/src/fusion_probe.h) | node 5 | every unit whose source computes (node 7 49) | every probed library source |
| public `solve_skeleton.h`, `solve_skeleton_stepped.h` | 20 | none | tests and demo; the public include directory is globbed at configure |

**Build unit 3 third**, while few sources include `wavefront_links.h`. A later change to any header unit 1 creates
recompiles all of node 7, so those headers should be right from unit 1's review.

**Merge candidates.** Use these if the verify cycles cost more than the units' size, which Q1 decides. Units 3 and 4 are
independent and small. Units 8 and 9 make one chain, as do 11 and 12 (one file), 13 and 14 (one file), and 16 and 17.
Merged, the solver is fifteen units, not twenty.

## Rules for every unit

- **Node 7 44–51 bind every unit.** Upstream's operations, order and comparisons. Every sort is `sort_stably` with
  `compare(a, b) < 0` as its predicate, and a first-of-sorted is sorted, never found by scanning for a minimum. No
  container's own order, no standard algorithm with a predicate that computes on a double, no strong value compared as
  such. At most four parameters, ids re-resolved after any growth, every loop bounded and none recursive.
- **Each unit's new sources join four lists.** These are [solver/CMakeLists.txt](../../solver/CMakeLists.txt),
  [unity_smoke.cpp](../../tests/smoke/unity_smoke.cpp) and [numeric_unity.cpp](../../tests/probes/numeric_unity.cpp)
  (configuring fails when a library source is missing from either), and, for a source that computes, a probe in
  [fusion_probe.h](../../solver/src/fusion_probe.h) joined into
  [fp_environment.cpp](../../solver/src/fp_environment.cpp) (node 7 49).
- **Each unit adds its pun checks for its own structs and parameter lists** (node 7 51), its rows to
  [test_manifest.txt](../../tests/test_manifest.txt), and its stage rows under `skeleton.solve_stages.<feature>.<row>`
  (proof 11). Q3 and Q4 settle the files.
- **Stage tests use exact hand-written states through the private headers** (proof 14, CT.R1). Every failure-kind row
  asserts exactly the state changed before it and nothing after.
- **Parallel writers can collide on helper names.** CPS.R72 gives every helper external linkage in `detail`. Two
  implementers writing at once can each add a same-named helper, which only the link or the unity smoke reveals. Each
  brief should say: search `solver/src` for a helper's name before adding it, and reuse what is there.
- **Upstream sites that no unit ports**, under node 7 3 and the deferral to node 8: the error model's uncertainty
  functions, `checkSharedParents`, `linkInitialRing`, the two primary-bisector lookups, `loopNeighbours`,
  `chargeSitingResidual`, `linkMergeGapOnWall`, `crossRingRuns`, `wallFacingGap`, third fronts, both layer refusals,
  `closeFlatRings`, the components and the logging.
- **Two near-twins are never consolidated** (amended by SSC.D275, seam S23; events §3). Node 6's `is_degenerate_ring`
  tests `abs(area) < bar`, where upstream's ring components test `!(abs(area) > bar)`; node 7 38's antiparallel test
  for the causality rate is written with `compute_hypotenuse`, where `wallsAreAntiparallel` uses
  `are_directions_same`. Each pair's results differ at the bar and on NaN, so an LE.R8 finding that merges either pair
  changes bits and is rebutted under LE.R7 and LE.R9. Every brief of units 2, 21 and node 8's units names both.

---

## Unit 1: State and graph

1. **Delivers** node 7 §1's `step_failure.h`, `solver_state.h`, `exterior_graph.h`, `edge_queries.h` and `graph_edits.h`.
   It also delivers events §1's type-only headers: `wavefront_member.h`, `arrival.h` and `collision_event.h` (with
   `collision_memo`), and `wavefront_links.h` holding only its three structs, which `solver_state` needs.
   - Node 7 decisions: 10 (already satisfied on the branch: `prepared_boundary::perceptual_floor` is merged), 11, 12,
     13, 14, 15, 16 with `non_finite_node`, 17, 18, 22 (the kinds), 23 and 24. The sentinel of decision 19 belongs to
     unit 5.
   - Events decisions: 3 at the type level, and 12, as `is_reflex` is in `edge_queries.h`.
   - Upstream it ports: the data of `solver-context.ts` `makeStraightSkeletonSolverContext`, with `weightOf`,
     `edgeRank`, `getInteriorWithId`, the parent readers, `projectRay`/`projectRayInterior`, `sourcePosition`,
     `isAccepted`, `accept`/`acceptAll`, `isReflexEdge`, `findOrAddNode`, `terminateEdgesAtPoint` and `crossWireEdges`;
     from `graph-helpers.ts`, `initBoundingPolygon`, `loopOfExteriorEdge`, `adjacentExteriorEdge` and `addInEdges`;
     `step-scope.ts`'s member record; and `wavefront-links.ts` `isLiveBisector`.
   - **Follow-up (amended by SSC.D275, seam S18):** the merged file-local `find_or_add_node(graph&, vector2)` is
     declared in `graph_edits.h`, as node 7 §1 now lists it, so node 8's flat rings call it rather than
     `terminate_edges_at_point` with no ids. It is a mechanical hoist with a stage row of its own; the lead attaches it
     to a brief.
2. **Files.**
   - New in [solver/src/](../../solver/src): `step_failure.{h,cpp}`, `solver_state.{h,cpp}`,
     `exterior_graph.{h,cpp}`, `edge_queries.{h,cpp}`, `graph_edits.{h,cpp}`, `wavefront_member.h`, `arrival.h`,
     `collision_event.h` and `wavefront_links.h` (structs only).
   - New in [tests/](../../tests): the suite entry `solve_stages_tests.cpp`, this unit's rows (Q3) and the pun-check
     file (Q4).
   - Edited: the four lists above, [tests/CMakeLists.txt](../../tests/CMakeLists.txt),
     [suites.h](../../tests/suites.h), [test_main.cpp](../../tests/test_main.cpp) and the manifest.
3. **Uses.**
   - Node 5: `make_basis`, `dot`, `are_same_point` with `arithmetic_same_point_box`, `is_finite`,
     `compute_coaxiality_floor`, `compute_angular_resolution`, `largest_finite_double`, `ray`, `segment`, and
     `sort_stably` for the re-sort of `in_edges`.
   - Node 6: `prepared_boundary`, `loop`, `loop_index`, and [ring.h](../../solver/src/ring.h)'s `get_next_index` and
     `get_previous_index` for the in-loop neighbour (LE.R8: no second copy of the stepping).
4. **Depends on** merged nodes 5 and 6 only. **Can be written alongside** unit 2, and units 3 and 4 against this
   roster's declarations.
5. **Stage rows** (`state`, `graph_edits`):
   - The exterior graph of the square and the L: node `i`, edge `i`, its target the next node of its own loop, its
     basis by `make_basis`, and the weights and loops copied.
   - A two-loop prepared boundary that wraps per loop (node 7 5 and 13), with `find_loop` and
     `get_adjacent_exterior_edge` both ways on both loops.
   - The tolerances derived once.
   - Edge ranks, including a bisector born at a point merged into an exterior node, which is primary (15).
   - Events 12's worked `is_reflex`: -0.707 at the L's vertex 3 and +0.707 at the square's vertex 0, with the weighted
     defect reproduced.
   - `terminate_edges_at_point`:
     - it finds the lowest id within the box, exterior nodes included;
     - a node it adds is at exactly the position given;
     - a non-finite position gives `non_finite_node` with nothing changed (proof 14);
     - `in_edges` re-sort ascending and keep duplicates (17).
   - `cross_wire`'s two in-edge additions, in order (18).
   - `accept_edges`, `is_accepted` and `is_live_bisector`.
   - One distinct fixed sentence per kind (24).
   - **Proof rows checkable at merge:** events 12's worked example and the `non_finite_node` failure row.
6. **Questions:** Q2 (which sources need a probe), Q3, Q4, Q5.

## Unit 2: Wall time, causality and denormalisation

1. **Delivers** `wall_time.h`, `causality_check.h` and `graph_denormalisation.h` of node 7 §1, and node 7 33–40.
   - Upstream: `wall-time.ts` `distanceToWallLine`, `inwardDistanceFromWall`, `clockwiseParentsOf` and `datingWallOf`;
     `causality-check.ts` (`deriveArrivals`, `checkWavefrontCausality`, `rateViolations`); `normalisation.ts`
     `denormaliseGraph`.
   - `inward_distance_from_wall` has one node 7 caller, unit 6. Coincidence's call is `chargeSitingResidual`'s, which
     is not ported.
2. **Files.** New in `solver/src/`: `wall_time.{h,cpp}`, `causality_check.{h,cpp}` and `graph_denormalisation.{h,cpp}`.
   New rows in `tests/`. Edits to the shared lists.
3. **Uses.**
   - Unit 1: `get_interior_edge`, `get_clockwise_parent` and `get_weight`, for the dating wall and the parents' bases.
   - Node 5: `compute_distance_to_supporting_line`, `compute_distance_to_segment`, `compute_hypotenuse`, `minimum`,
     `rotate_clockwise_90`, `dot` and `cross`.
   - Node 6: `denormalise_position`, `denormalise_length`, `to_unit_factor`, `causality_detail` and `causality_oracle`.
4. **Depends on** unit 1's declarations; it builds after unit 1. **Can be written alongside** every other unit, from now.
5. **Stage rows** (`causality`, `denormalisation`):
   - 35's worked example: unit weights, source 0.5, target 0.4 and floor 1e-6 violate with magnitude 0.1, and 0.6 does
     not. A weighted pair checks the cross-multiplication.
   - Clearance in 36's arrangement.
   - Direction: a travel at the floor is skipped, a NaN travel violates, and the magnitude is `-dot * length * to_unit`
     (37).
   - Rate: a negative rate violates unless the parents are antiparallel by the `compute_hypotenuse` form, and a NaN rate
     does not (38). No corpus case reports a rate violation, so proof 14 names this row.
   - Ordering and element kinds (39).
   - Dating per 34: an exterior node at zero, an interior one by its first incident interior edge with in-edges first,
     and a node with none skipped.
   - Lengths carried by `to_unit_scale` (33).
   - Denormalising moves positions and present `max_offset` alone; bases, weights and the length sentinel stay (40).
   - **Proof rows:** proof 14's four causality oracles.
6. **Questions:** none.

## Unit 3: Wavefront links

1. **Delivers** events §1's `orbit.h` and the nine functions of `wavefront_links.h`, and events 1–8. The 64-hop walk of
   cuts in events 5 is unit 14's.
   - Upstream: `wavefront-links.ts` (`orbit`, `storedClockwiseOf`, `retireBisector(s)`, `linkInitialRings`,
     `areNeighbours`, `pairCollapseSides`, `exteriorFaceIsClosed`, `ringsOfWavefront`, `ringsAmong`,
     `wavefrontSegmentsOf` and `linkGuardRefuses`).
2. **Files.**
   - New: `solver/src/orbit.h` and `wavefront_links.cpp`.
   - Edited: unit 1's `wavefront_links.h` gains the declarations.
   - New rows in `tests/`.
3. **Uses** unit 1: `solver_state`, `wavefront_member`, `birth_token`, `is_live_bisector`, `get_interior_edge`,
   `get_adjacent_exterior_edge`, `colliding_edges` and `wavefront_segment`.
4. **Depends on** unit 1. **Can be written alongside** units 2, 4 and 8.
5. **Stage rows** (`links`):
   - Events 2's square: bisector 4 has clockwise parent 0, widdershins parent 3, clockwise neighbour 5 and widdershins
     neighbour 7, and 5's widdershins parent is 0.
   - The first rings wrap within each of two loops.
   - Retiring empties both slots.
   - A token ends an orbit, is never live and equals no id (4).
   - An orbit stops before a repeat (the start included) and at an absent link (5).
   - Rings, and rings among a set (6).
   - Segments ascend with their clockwise link (7).
   - Each of the neighbour guard's four refusals (8).
   - A face is closed, and the sides of a collapse.
   - `link_initial_rings` and `retire_bisectors` on rings of two and of four.
   - **Proof rows:** proof 14's link-writer rows for these two writers, and the token half of "a layer with a stale
     token".
6. **Questions:** Q5.

## Unit 4: Arrivals

1. **Delivers** `arrivals.h` (events §1), events 16–21, and the operand order of `project_to_perpendicular` (83).
   Events 22 is honoured by the callers, which pass the held window.
   - Upstream: `collision-helpers.ts` `timeOf`, `compareArrivals`, `byArrival`, `laterArrival`, `arrivalOf`,
     `birthArrivalOf`, `nodeBirthArrival`, the value of `sourceOffsetDistance`, `arrivalsShareMoment` and `momentBar`.
   - Not ported: the per-pair window functions and every uncertainty (DIFF-09).
2. **Files.** New: `solver/src/arrivals.{h,cpp}`, and rows in `tests/`.
3. **Uses.**
   - Unit 1: `arrival.h`, `get_edge_rank`, `get_clockwise_parent`, `get_weight`, `get_source_position` and
     `make_edge_ray`.
   - Node 5: `project_to_perpendicular`, `size_of_vector` (the root of squares), `is_offset_rate_zero`, `cross`,
     `minimum`, `is_nan` and `arrival_moment_ulps`.
4. **Depends on** unit 1. **Can be written alongside** units 2 and 3.
5. **Stage rows** (`arrivals`):
   - 19's worked (1, 1) against (3, 2): earlier.
   - `compare_arrivals` at equality, at each side of `window * minimum(w1, w2)`, at an exact zero, on both zeros and on
     NaN, which is `later`.
   - A sort at window zero keeps exact ties (20).
   - The later arrival is the second where its comparison is NaN (21).
   - A zero source plus a -0 travel is +0, with the rate-zero substitution (18).
   - The source offset of a primary bisector and of a secondary one (17).
   - Events 83's worked cross: +0.707, and -0.707 with the operands exchanged.
   - A moment at 64 ulps with `<=`.
   - **Proof rows:** proof 14's comparator rows for the three arrival comparators.
6. **Questions:** R5 (the held window's type).

## Unit 5: Bisectors

1. **Delivers** `bisection.h`: `bisection`, `initialise_wavefront`, `create_bisector` and `bear_bisector` with
   `accepted_parent`.
   - Events 9–15. From node 7: 19's sentinel at birth, 14's growth of `accepted` and `wavefront` with `graph.edges`,
     and 25's initialisation that cannot fail.
   - Upstream: `algorithm-helpers.ts` `addBisectionEdge`, `bisectorOffsetRate`, `ensureBisectionIsInterior`,
     `createBisectionInteriorEdge`, `bisectWithParams` and `initInteriorEdges`, with `solver-context.ts`
     `updateMaxOffset`.
2. **Files.** New: `solver/src/bisection.{h,cpp}`, and rows in `tests/`.
3. **Uses.**
   - Unit 1: the edge queries, `is_accepted` and `get_adjacent_exterior_edge`.
   - Unit 3: `link_initial_rings`.
   - Unit 4: `make_arrival` and `get_time`.
   - Node 5: `make_weighted_bisected_basis`, `negate`, `cross`, `is_sine_below` with `zero_rate_sine_bar`,
     `intersect_rays`, `minimum` and `largest_finite_double`.
4. **Depends on** units 1, 3 and 4. **Can be written alongside** units 6, 8, 9 and 10.
5. **Stage rows** (`bisectors`):
   - 10's worked example: at the L's vertex 3 the sum is (1, 1), the rate -0.707 and the basis (-0.707, -0.707); the
     square's vertex 0 keeps (0.707, 0.707).
   - A zero rate leaves the sign to the parents' order (11).
   - An accepted parent fails before any change: `accepted_parent` with graph, `accepted` and `wavefront` unchanged
     (9).
   - The bound scan: both parents skipped, both rays tested, and a NaN skipped (13, DIFF-27).
   - `max_offset` ignores a negative time, keeps the minimum and stores zero and NaN (14, DIFF-28).
   - The first bisectors in id order, with their parents, on the square, the L and two loops (15).
   - The length is `largest_finite_double`.
   - **Proof rows:** the worked examples of events 10, and the `accepted_parent` row on its birth side.
6. **Questions:** none.

## Unit 6: Splits

1. **Delivers** `split_validation.h` (`find_validating_segments`) and `split_events.h` (`make_split_via_bisector`,
   `make_split_from_wall`).
   - Events 32–41, and 83's `project_from_perpendicular` operands.
   - It raises `broken_wavefront_link`, and `accepted_parent` on the from-wall form.
   - Upstream: all of `generate-split-event.ts` but its budgets, and `solver-context.ts` `validateSplitReachesEdge`,
     `vertexAtOffset` and `activeExteriorEdgeSegments`' broken-link throw.
   - **Declares `make_vertex_at_offset` in `split_validation.h`** (amended by SSC.D275, seam S17), never file-local:
     node 8's `wavefrontVertexAt` reads a ring's polygon by it. It gets a stage row of its own.
2. **Files.** New: `solver/src/split_validation.{h,cpp}` and `split_events.{h,cpp}`, and rows in `tests/`.
3. **Uses.**
   - Unit 1: `step_members`, the edge queries and the event types.
   - Unit 2: `inward_distance_from_wall`.
   - Unit 3: `find_linked_segments` and `is_refused_by_neighbours`.
   - Unit 4: `make_birth_arrival`, `compare_arrivals` and `get_time`.
   - Node 5: `intersect_rays`, `project_from_perpendicular`, `position_along_ray`,
     `compute_weighted_rate_sum_rounding_bound`, `cross` and `negate`.
4. **Depends on** units 1–4. **Can be written alongside** units 5, 8, 9, 10 and 13.
5. **Stage rows** (`splits`):
   - The L's vertex 3 against wall 5 gives -0.707 and may strike, and a positive cross refuses (32).
   - 35's worked incenter: `(2 * 1 - 0 * 1) / 1.414` is 1.414, the point (1, 1) at distance 1; a negative distance is
     discarded.
   - The two spellings of the rate differ on an exact zero (33).
   - The divisor bound, on both forms (34).
   - The direct strike: no addition, a negative kept, and the forward length where only the reversed ray reached (36).
   - Reaching the line (37).
   - Which segment each form takes, and the two entries' different guards (38).
   - A broken link outside the step fails this one, and the validating segments ascend (39).
   - A not-yet-born end refuses, and both end rays must converge (40).
   - The split keeps the kind of the instigator against the wall's forward ray (41).
   - Events 83's second clause.
   - **Proof rows:** events 32 and 35's worked examples, and the raise side of `broken_wavefront_link` and
     `accepted_parent`. Their "changed before it" rows need units 7 and 11 (Q12).
6. **Questions:** the largest section. If a reviewer cannot read it in one sitting, cut it at the file boundary, with
   validation first.

## Unit 7: Pair pricing and the memo

1. **Delivers** `collision.h`: `collide_interior_edges`, `find_or_compute_collision`, `price_head_on_pair` and
   `find_best_collision`.
   - Events 23–31 and 75.
   - Upstream: `collision-helpers.ts` `collideInteriorEdges`, `meetHeadOn`, `offsetRate`, the value of
     `makeOffsetDistance`, `priceHeadOnPair`, `collideEdges`, `findOrComputeCollision` and `bestNonPhantomCollision`.
2. **Files.** New: `solver/src/collision.{h,cpp}`, and rows in `tests/`.
3. **Uses.**
   - Units 1, 3 (`are_neighbours`), 4 and 6.
   - Node 5: `intersect_rays`, `compute_weighted_rate_sum_rounding_bound`, `is_offset_rate_zero`,
     `position_along_ray`, and `sort_stably` for the best event.
4. **Depends on** units 1, 3, 4 and 6. **Can be written alongside** units 5, 8–10, 13 and 14.
5. **Stage rows** (`pricing`, `memo`):
   - The kinds with no event, and head-on rates that cancel (23).
   - The head-on numerator (24).
   - Phantom, and adjacency read from the stored links (25).
   - The later arrival, at the point on the instigator's ray (26).
   - On the L, a primary reflex instigator's two splits come first, widdershins first (27).
   - `out_of_bounds` keeps every field (28).
   - The memo's key order, and an event that stays non-adjacent after its two became neighbours (29).
   - A reflex instigator is never memoised (30).
   - An empty answer is memoised and a failure is not (31).
   - The best event (75).
   - **Proof rows:** `broken_wavefront_link` with "the memo alone" changed.
6. **Questions:** none.

## Unit 8: Event order

1. **Delivers** `event_order.h`: `compare_edge_ids`, `find_earliest_moment` and `order_pairwise_events`. Events 45–49.
   - Upstream: all of `event-order.ts`.
2. **Files.** New: `solver/src/event_order.{h,cpp}`, and rows in `tests/`.
3. **Uses.**
   - Unit 1: `make_edge_ray` and the event types.
   - Unit 4: `compare_arrivals` at zero and `do_arrivals_share_moment`.
   - Node 5: `sort_stably`, `dot` and `compute_hypotenuse`.
4. **Depends on** units 1 and 4. **Can be written alongside** units 3, 5–7, 10, 13 and 14.
5. **Stage rows** (`event_order`):
   - Moments by single linkage with `<=` (45).
   - The order: moment, priority, place, then ids, instigator before target (46).
   - Nearer along a shared bisector, the first unblocked placed and the first unplaced on a cycle (47, DIFF-54).
   - The distance along a ray (48).
   - Columns and cells, with `!(next - previous > floor)` on NaN (49).
6. **Questions:** none.

## Unit 9: Coincidence

1. **Delivers** `coincident_events.h`: `merge_position`, `merge_anchor`, `coincident_merge`, `cluster_merges` with
   `unanchored_merge`, `find_sited_positions` and `do_merges_share_an_edge`. Events 50–53.
   - Upstream: all of `coincident-events.ts` but `chargeSitingResidual`.
2. **Files.** New: `solver/src/coincident_events.{h,cpp}`, and rows in `tests/`.
3. **Uses.**
   - Units 1 and 4, and unit 8's `compare_edge_ids`.
   - Node 5: `compute_hypotenuse`, `are_same_point` with `arithmetic_same_point_box`, and `sort_stably`.
4. **Depends on** units 1, 4 and 8. **Can be written alongside** units 5–7, 10, 13 and 14.
5. **Stage rows** (`coincidence`):
   - The visit order, the nearest anchor strictly within the floor, and the earlier anchor on a tie (50).
   - The position nearest the centroid, ties to the lesser x then y, edges ascending and merges ordered by least edge
     (51).
   - `unanchored_merge` both ways, and by a NaN position (52).
   - Siting reads voided splits, and leaves a cluster at one point untouched (53).
   - **Proof rows:** the raise side of `unanchored_merge` (Q12).
6. **Questions:** none.

## Unit 10: Terminal ladder

1. **Delivers** `terminal_ladder.h`: `closure_position`, `terminal_rung`, `find_distinct_parents`,
   `find_degenerate_closure`, `climb_terminal_ladder` and `apply_closure`.
   - Events 77–80 and 82, with the `coaxial_completion` diagnostic.
   - Upstream: all of `terminal-ladder.ts`.
2. **Files.** New: `solver/src/terminal_ladder.{h,cpp}`, and rows in `tests/`.
3. **Uses.**
   - Unit 1: `terminate_edges_at_point` and `accept_edges`.
   - Unit 3: `retire_bisectors`.
   - Unit 4: the arrivals, at the held window.
   - Node 5: `intersect_rays`, `compute_symmetric_lateral_offset`, `are_directions_same` and `is_sine_below`.
4. **Depends on** units 1, 3 and 4. **Can be written alongside** units 5–9, 13 and 14.
5. **Stage rows** (`ladder`):
   - The rung order (77).
   - The degenerate closure's anchor, birth and window rules (78).
   - The parallel closure's conditions and lowest-id anchor (79).
   - The coaxial completion's choice. Its diagnostic is pushed first and stays (80).
   - A closure terminates, culls, accepts and retires; `culled` is set only there (82; node 7 19).
6. **Questions:** none.

## Unit 11: The pair

1. **Delivers** `terminal_cases.h`'s `handle_pair` with `no_pair_event`. Events 72–75, and 81's pair half (a completion
   is cross-wired and priced nowhere).
   - Upstream: `algorithm-termination-cases.ts` `handleInteriorEdgePair`, `tryAttachEdgeToNode`, `pointLiesOnRay` and
     `resolveEdgesPointingAtNodes`.
2. **Files.** New: `solver/src/terminal_cases.{h,cpp}`, which unit 12 extends, and rows in `tests/`.
3. **Uses.**
   - Unit 1: termination, cross-wiring and acceptance.
   - Unit 3: `retire_bisectors`.
   - Unit 4: `find_node_birth_arrival` and `make_birth_arrival`.
   - Unit 7: `collide_interior_edges` and `find_best_collision`.
   - Unit 10: the closure and the ladder.
   - Node 5: `is_sine_below` with `point_on_ray_sine_bar`, `size_of_vector` and `dot`.
4. **Depends on** units 1, 3, 4, 7 and 10. **Can be written alongside** units 8, 9, 13, 14 and 15.
5. **Stage rows** (`pair`):
   - Snapping, and retrying the bisector left (72).
   - The handler's order, with a snap kept on failure (73).
   - The leading source of a co-linear event (74).
   - The completion is cross-wired (81).
   - `no_pair_event` with its snaps kept.
   - **Proof rows:** that failure row, and the snap half of `broken_wavefront_link`'s.
6. **Questions:** Q10.

## Unit 12: The triangle

1. **Delivers** `handle_triangle` with `no_triangle_event`, and `determinant3`, which is this node's (node 7 53).
   Events 76, and 81's triangle half.
   - Upstream: `cofactorColumnSum`, `determinant3`, `solveTerminalPoint`, `solveTerminalTriangle`, the pairings and
     `handleInteriorEdgeTriangle`.
2. **Files.** Unit 11's `terminal_cases.{h,cpp}` gains the triangle, and rows are added in `tests/`.
3. **Uses.**
   - Units 1, 3 and 4.
   - Unit 7: `collide_interior_edges`, `price_head_on_pair` and `find_best_collision`.
   - Unit 10: `find_distinct_parents` and the ladder.
   - Node 5: `compute_determinant3_triple_sum`, `compute_determinant3_rounding_bound`,
     `compute_cramer_quotient_rounding_bound` and `rotate_clockwise_90`.
4. **Depends on** units 7, 10 and 11. **Can be written alongside** units 13–15.
5. **Stage rows** (`triangle`):
   - The three-line solve over exactly three distinct parents, refused at the determinant's bound and at a negative
     offset.
   - The six pairings in order, then the ladder.
   - A completion priced head-on at the midpoint, and all three terminated.
   - `no_triangle_event` with nothing changed.
6. **Questions:** Q10.

## Unit 13: Layer links, births and gaps

1. **Delivers** `layer_links.h`'s types: `pending_birth`, `division`, both successor maps, `layer_links`,
   `split_strike` and `merge_gap`. Its functions: `link_pair_collapse` with `non_adjacent_collapse`,
   `link_vertex_to_vertex`, `link_merge_gap`, `link_birth` and `settle_layer`.
   - Events 54–57, 59, 61 and 62, and events 4's reading of a stale token.
   - Upstream: `layer-links.ts`'s state, `linkPendingBirth`, `linkBirth`, `settleLayerLinks`, `bracketOf`, `linkGap`,
     `linkPairCollapse`, `linkVertexToVertex` and `linkMergeGap`.
2. **Files.** New: `solver/src/layer_links.{h,cpp}`, which unit 14 extends, and rows in `tests/`.
3. **Uses.**
   - Unit 1's member types.
   - Unit 3: `find_orbit`, `retire_bisectors` and `find_collapse_sides`.
   - Unit 5: `bisection`.
4. **Depends on** units 1, 3 and 5. **Can be written alongside** units 6–12.
5. **Stage rows** (`layer_links`):
   - Two equal births stay two (54).
   - 55's worked gap: 4 and 5 of the square give parents 1 and 3, between 7 and 6.
   - The collapse's direction, and `non_adjacent_collapse` (56).
   - The vertex-to-vertex parents, with both gaps read before either participant retires (57).
   - The retire and link order on rings of two and four (59).
   - A token's writes to itself do nothing (61).
   - Settling in creation order (62).
   - A stale token in a later layer.
   - **Proof rows:** link writers on rings of two and four, and "a layer with a stale token".
6. **Questions:** Q10. The merge half of 59 is tested in unit 15, where `bear_whole_merge` retires (`bear_merge` links every gap and retires nothing, SSC.D393).

## Unit 14: Layer links, splits and partitions

1. **Delivers** `link_split`, `measure_partition_arc`, `find_births_closed_at_one_node` and `find_droppable_births`.
   - Events 58, 60, events 5's 64-hop walk of cuts, 68's second sentence, and 69's arc and links rule.
   - Upstream: `cutSegment`, `successorOn`, `alongEdge`, `ringThrough`, `struckPiece`, `linkSplit`, `exteriorGap`,
     `partitionArc`, `parentsOf`, `droppableBirths` and `birthsClosedAtOneNode`.
   - **The struck-piece helper takes the striker's ring from its caller** (amended by SSC.D275, seam S19; events 60), as
     upstream's `struckPiece` does: `link_split` passes the ring through the instigator, and node 8's
     `link_merge_gap_on_wall` will pass the union of the rings through the last arrival and the first departure. The
     helper never computes the instigator's ring itself. It and `cutSegment` are written so that node 8's function,
     added to `layer_links.cpp`, calls them unchanged.
2. **Files.** Unit 13's `layer_links.{h,cpp}` gains these, and rows are added in `tests/`.
3. **Uses.**
   - Unit 13.
   - Unit 1: `find_loop` and `get_adjacent_exterior_edge`.
   - Unit 3: `find_orbit`.
   - Node 5: `dot` and `subtract`.
4. **Depends on** unit 13. **Can be written alongside** units 6–12 and 15.
5. **Stage rows** (`layer_links`, continued):
   - A split's two births and where they stand (58).
   - The struck segment through one successor step and the cuts, and the piece rule (60).
   - The 64-hop bound.
   - The arc.
   - Closure at one node.
   - The drop rule.
   - `link_split` on rings of two and four.
6. **Questions:** Q10.

## Unit 15: Merges, vertex and whole events

1. **Delivers** `vertex_event.h`, the type-only `cross_ring_runs.h` and `third_fronts.h`, and `whole_events.h`, as
   events §1 lists them (amended by SSC.D275, seam S1 to S4):
   - `vertex_event.h`: `merge_arrivals`, `ring_arrivals`, `bear_merge`, and declared rather than file-local, as node 8
     calls them from other files, `merge_run`, `find_contiguous_runs`, `make_merge_gaps` and `bear_gaps` (S3). `bear_merge` is a faithful `bisectionsForMerge`: it links every gap and retires nothing (SSC.D393).
   - `cross_ring_runs.h` and `third_fronts.h`: `cross_ring_runs`, `merge_placement`, `facing_gap`, `third_front_cut`
     and `third_front`, types alone; node 8 adds their functions and `.cpp` files (S1).
   - `whole_events.h`: `whole_merge` as `{merge, placement, meeting}` with `merge_placement` and an optional
     `third_front`, `merge_termination`, `find_whole_events`, and `bear_whole_merge`, the one dispatch of a whole
     merge's bearing (S2). On node 7 every placement is the ring alternative, `meeting` is always empty, and
     `bear_whole_merge` implements the ring alternative alone, through `bear_merge` with the termination's arrivals and
     node, and retires `at.arrivals` once after its dispatch for every placement (SSC.D393); node 8 adds the cross and on-wall alternatives inside it.
   - Events 64's test of wholeness on a step of one ring (S4), and 59's merge order: every gap is linked before anything
     retires. `find_whole_events` builds the ring placement; node 8 adds the cross path inside the same function.
   - Upstream: `vertex-event.ts` `contiguousRuns`, `mergeGaps`, `bearGap(s)` and `bisectionsForMerge`; `whole-events.ts`
     `asWholeEvents` and `bisectionsOfWholeMerge` on one ring.
2. **Files.** New: `solver/src/vertex_event.{h,cpp}`, `whole_events.{h,cpp}`, `cross_ring_runs.h` and
   `third_fronts.h`, and rows in `tests/`.
3. **Uses.**
   - Unit 9: `cluster_merges`, `coincident_merge` and `do_merges_share_an_edge`.
   - Unit 13: `link_merge_gap` and `merge_gap`.
   - Units 1 and 3, and unit 1's `collision_event` and `wavefront_segment` for the third-front types.
4. **Depends on** units 1, 3, 9 and 13. **Can be written alongside** units 10–12, 14, 16 and 17.
5. **Stage rows** (`merges`):
   - Runs and gaps on a ring, through the declared `find_contiguous_runs`, `make_merge_gaps` and `bear_gaps`.
   - The merge's link-then-retire order on rings of two and four, on `bear_whole_merge` (SSC.D393).
   - Whole against not whole, every placement the ring alternative and every `meeting` empty.
   - `bear_whole_merge` on a ring placement bears what `bear_merge` bears for the same arrivals and node.
   - `unanchored_merge` passed through.
   - The pun checks cover `whole_merge`, `merge_termination`, `third_front_cut` and `third_front`.
6. **Questions:** none.

## Unit 16: Layer events and collision handling

1. **Delivers** `layer_events.h` (`create_collisions`, `select_layer_window`) and `collision_handling.h`
   (`handle_collision_event`).
   - Events 42–44, 66, 67, and 68's first sentence (the count of births).
   - Upstream: `createCollisions`, `exteriorParentsOfSubPolygon`, `layerWindow` and `collision-handling.ts`.
2. **Files.** New: `solver/src/layer_events.{h,cpp}` and `collision_handling.{h,cpp}`, and rows in `tests/`.
3. **Uses.**
   - Unit 7: `find_or_compute_collision`.
   - Unit 4: the arrivals.
   - Unit 1: `is_accepted`, `is_reflex` and the rank.
   - Unit 3: `are_neighbours` and `find_collapse_sides`.
   - Units 13 and 14: the three link writers.
   - Node 5: `sort_stably`.
4. **Depends on** units 7, 13 and 14. **Can be written alongside** units 15 and 17.
5. **Stage rows** (`layer_events`):
   - The gathering order, with duplicate exterior parents (42, 43).
   - The window is a prefix, never a filter (44).
   - An accepted participant bears nothing (66).
   - Adjacency is asked again (67).
   - The count of births.
6. **Questions:** none. The node 8 seam (SSC.D275) changes nothing this unit declares or calls.

## Unit 17: Births and children

1. **Delivers** `layer_births.h` (`partition_birth_ids`, `layer_births`, `bear_births`) and `layer_children.h`
   (`child_group`, `order_child_steps`, `find_children_of_one_ring`). Events 68–71.
   - (Amended by SSC.D275, seam S7 and S20.) `order_child_steps` is upstream's `orderChildren` alone, over
     `std::span<child_group const>` groups, an explicit `outgoing` span and the `partition_birth_ids`, so node 8 passes
     components as groups and an outgoing list without the closed flat rings' ids. It never wraps a component as a
     `wavefront_ring` and never takes a modified copy of `layer_births`.
   - `find_children_of_one_ring` is upstream's `childrenOfOneRing`: one child of all the outgoing where there is no
     partition birth, else each of `find_rings_among`'s rings as a `child_group` through `order_child_steps` (events
     71, on a step of one ring). Unit 18's children phase calls it.
   - Upstream: `bearBirths`, `selectPartitionEvents`, `orderChildren` and `childrenOfOneRing`.
2. **Files.** New: `solver/src/layer_births.{h,cpp}` and `layer_children.{h,cpp}`, and rows in `tests/`.
3. **Uses.**
   - Unit 5: `bear_bisector`.
   - Units 13 and 14: `link_birth`, `settle_layer`, the arc, the drop rule and closure at one node.
   - Unit 3: `find_rings_among`.
   - Node 5: `sort_stably`.
4. **Depends on** units 5, 13 and 14. **Can be written alongside** units 15 and 16.
5. **Stage rows** (`births`):
   - A ring of pending births at one node is never born (68).
   - The partition order and its drop (69).
   - The outgoing order and numbering (70).
   - One child when there is no partition birth, otherwise per ring with its claim (71), through
     `find_children_of_one_ring`.
   - `order_child_steps` on groups that are not rings and on an outgoing list shorter than the births' (S7).
   - `accepted_parent` partway through the births.
6. **Questions:** none.

## Unit 18: The layer

1. **Delivers** `layer.h`'s `handle_layer` with `no_layer_event`.
   - Events 63–65, and 81's layer half (a completion is its one event).
   - Upstream: `handleInteriorNGon`, `terminalLadderLayer`, `resolveLayerEvents` on one ring, `resolvePairwise`,
     `resolveWhole`, `resolveWholeMerge` and `resolveSplits`.
   - (Amended by SSC.D275, seam S2, S5, S6 and S8.) `handle_layer`'s body is upstream's phases of `handleInteriorNGon`
     as named calls, in its order: `create_collisions`, `select_layer_window`, the ladder phase where there is none, the
     resolution phase, the resolving phase (pairwise or whole), `bear_births`, the children phase. Upstream's fifth
     phase, `refuseUnsettledLayer`, is node 8's and is not written; node 8 adds its call between resolution and
     resolving.
   - The ladder phase is a function of its own, upstream's `terminalLadderLayer`, around unit 10's ladder, so node 8
     adds its ring check (no event on several rings) as one guard before the first rung (S6).
   - The resolution phase, upstream's `resolveLayerEvents`, returns the final event set and its resolution together, so
     node 8 attaches third fronts inside it (S5).
   - Whole resolution bears each merge through unit 15's `bear_whole_merge` with a `merge_termination` of its
     terminated arrivals and node, and never calls `bear_merge` directly (S2).
   - The children phase has the step's input, the final event set and the births in scope, and calls unit 17's
     `find_children_of_one_ring`, so node 8 adds the several-ring children beside it (S8).
   - All of these but `handle_layer` stay file-local in `layer.cpp`, as only it calls them.
2. **Files.** New: `solver/src/layer.{h,cpp}`, and rows in `tests/`.
3. **Uses** units 16, 17 (`bear_births`, `find_children_of_one_ring`), 15 (`find_whole_events`, `bear_whole_merge`),
   10, 8 and 9 (`find_sited_positions`), unit 7 (`price_head_on_pair`), and unit 1.
4. **Depends on** units 8, 9, 10, 15, 16 and 17. **Can be written alongside** unit 19.
5. **Stage rows** (`layer`):
   - The phase order (63).
   - Narrowing, then pairwise (64).
   - Whole resolution's order, and a merge that terminates and accepts two or more arrivals before it bears (65).
   - A closure that ends the step, and a completion that becomes the layer.
   - `no_layer_event` with nothing changed.
   - The square solved as one layer.
6. **Questions:** none.

## Unit 19: The driver

1. **Delivers** `step_driver.h`: `step_input`, `step_output`, `step_limit`, `step_observer`, `make_step_limit`,
   `advance_steps`, `accept_closed_faces` and `drive_steps`.
   - Node 7 4 (`several_rings` with its `multi_ring_step_refused` diagnostic), 20, 21 and 25–32, `one_bisector_child`
     and `step_limit_reached`.
   - Upstream: `step-driver.ts` `handleAlgorithmStepInput`, `stepAlgorithm` and `driveSteps`; `step-scope.ts`; and
     `tryToAcceptExteriorEdge`.
2. **Files.** New: `solver/src/step_driver.{h,cpp}`, and rows in `tests/`.
3. **Uses** unit 3 (`find_rings`, `is_face_closed`), units 11 and 12 (the handlers), unit 18 (`handle_layer`) and unit 1
   (`step_members`).
4. **Depends on** units 3, 11, 12 and 18. **Can be written alongside** unit 20.
5. **Stage rows** (`driver`):
   - The first boundary, with its input and no failure (25).
   - The inputs share one state, in order (26).
   - Dispatch, and `step_members` held however a call ends (27).
   - A child of none is dropped and a child of one fails (28).
   - Acceptance happens only at a boundary and is never withdrawn (29).
   - What the observer sees (30).
   - The limit of `16 * n + 64` on steps and edges. A limit of 1 gives the failure, its boundary and no input left
     (31): the stage half of proof 11's `diff_07` exhausted row.
   - A hand-written step of two rings refused with nothing else changed (4).
6. **Questions:** none.

## Unit 20: Pipeline and public solves

1. **Delivers** `solve_pipeline.h` (`solve_observed`) and the public `solve_skeleton.h` and `solve_skeleton_stepped.h`,
   with the changelog line.
   - Node 7 4–9, 12, 25's start, 41–43 and 52.
   - Upstream: `solve-entry.ts` `solveSkeleton`, `solveSkeletonObserved`, the simple path of `solveUnitPolygon` and
     `verifySolvedGraph`, `summarise`, the push helpers, `findUnresolvedInteriorEdgeIds`, `solveSkeletonStepped` and
     `denormaliseSnapshots`; `step-driver.ts` `runSimplePolygon`.
2. **Files.**
   - New: `solver/include/skeleton_solver/solve_skeleton.h` and `solve_skeleton_stepped.h`, and
     `solver/src/solve_pipeline.{h,cpp}`, `solve_skeleton.cpp` and `solve_skeleton_stepped.cpp`.
   - Edited: [CHANGELOG.md](../../solver/CHANGELOG.md), unity smoke's public includes and
     [public_types_pun_checks.cpp](../../tests/public_types_pun_checks.cpp).
   - New rows in `tests/`.
3. **Uses.**
   - Node 6: `prepare_boundary` and `is_blocking`.
   - Unit 1: `make_solver_state`.
   - Unit 5: `initialise_wavefront`.
   - Unit 19: `drive_steps` and `make_step_limit`.
   - Unit 2: `denormalise_graph` and `find_causality_violations`.
4. **Depends on** units 2, 5 and 19. **Can be written alongside** unit 21.
5. **Stage rows** (`pipeline`):
   - The stepped result is `solve_skeleton`'s bit for bit, and a second solve is identical (7).
   - A refusal comes back unchanged with no snapshot (8).
   - The order of the diagnostics (41).
   - `complete` (42).
   - Snapshots and `first_failed_snapshot` (43).
   - A holed input: snapshot 0, then the refusal, `step_failure`, `unresolved_edges` and incomplete (4, 5).
   - This is the first whole solve. Every corpus case can be run locally from here, but no suite row exists until unit
     22.
6. **Questions:** none.

## Proof tail (outside the asked split; listed for its waits)

- **Unit 21, suite support.**
  - New in `tests/`: `case_solve`, `solve_comparison` (`find_trace_differences`, through `solve_observed`'s observer,
    proof 13), `solve_invariants` (`find_unsoundness`, proof 9) and `wavefront_invariants` (`find_wavefront_breaches`,
    W1–W4, a port of `wavefront-check.ts`, DIFF-33).
  - New in [tools/oracle_reader/](../../tools/oracle_reader): `solve_index` (Q8).
  - It depends on unit 20. Its index row needs the data. It does not need `demo/document`.
  - `wavefront_invariants` reads only links, so it could come with unit 3 as a check for the link writers.
- **Unit 22, suites and known reds.**
  - New in `tests/`: `solve_steps_tests`, `solve_sound_tests` and `single_loop_tests`.
  - Also: the 33 known-red manifest lines, the issue notes' row names, the `jittered-ring-clearance` note and the
    core index.
  - It depends on unit 21, the data and `demo/document`.
- **Unit 23, parity.**
  - New: `tests/parity/main.cpp`. That directory does not exist yet; its parent [tests/](../../tests) does.
  - Edited: [Scripts/dev.py](../../Scripts/dev.py) and its tooling tests, and `CLAUDE.md`'s line, which goes to the
    user.
  - It depends on unit 22, the data and `demo/document`. Its gate half waits on node 1's unit 3 (Q11).

- **Unit 24, the demo's move to a solved source.**
  - Not in any numbered unit above: the demo's source of results moves from the oracle's files to the C++ solver's own
    public solve (roadmap node 4's "from node 7").
  - It depends on unit 20, per the survey at `Saved/Reviews/standalone-solver-s9/fanout-table.md`.

## Shared files and in-flight collisions

- **Every unit appends to the same shared files:** the four source lists, the manifest (a configure dependency, so every
  unit reconfigures) and the pun-check file. A computing unit also edits `fusion_probe.h`, which every probed source
  includes.
- **`feature/demo-document` edits [tests/CMakeLists.txt](../../tests/CMakeLists.txt), `suites.h`, `test_main.cpp`
  and the manifest** (+1,230 lines). Unit 1's registration of the `solve_stages` suite meets those lines.
- **The LLVM 22 worktree has uncommitted edits to `tests/CMakeLists.txt`**, the root `CMakeLists.txt` and
  `tests/refused_change.cpp`.
- **The data worktree touches `tools/oracle/` alone**, so it collides with no solver unit.

## Questions

- **Q1. Which verify tier closes a unit?** Proof 32 says each unit closes on `verify all`, because each adds a fusion
  probe to the environment check. SSC.D208 narrows a unit to `verify`, but keeps `verify all` for a change to "the
  environment check". Does joining a new source's probe into `is_fp_environment_supported` count? With about eighteen
  computing units this sets the split's cost: if it does, merge the candidates above.
- **Q2. Which sources need a probe?** Node 7 49 says "a source that computes"; `fusion_probe.h` says "does
  floating-point arithmetic". Does a source that only compares, or only calls node 5 (`exterior_graph.cpp`,
  `graph_edits.cpp`, `step_driver.cpp`), need one?
- **Q3. Where do the stage tests live?** Proof §1 names one `tests/solve_stages_tests.cpp`. Twenty units appending to it
  make a file of several thousand lines that parallel writers conflict in. Boundary's established form is an entry
  file, a rows header and one file of rows per feature. May the units add `solve_stages_<feature>_tests.cpp` and a rows
  header under the one suite?
- **Q4. Which file holds the pun checks, and what do they cover?** No roster names the file; by analogy it would be
  `tests/single_loop_pun_checks.cpp`. `find_orbit` is a template and `step_observer` a `std::function` alias, so
  `SKELETON_SOLVER_CHECK_PARAMETERS(decltype(...))` cannot name them as declared. Are they exempt under decision 51, or
  checked through an instantiation?
- **Q5. `wavefront_links.h` holds the struct that `solver_state` holds by value, beside nine functions that take
  `solver_state`.** So `solver_state.h` includes those declarations, unit 1 must create the header half-filled, and
  unit 3's additions recompile all of node 7. See R1.
- **Q6. Do the step and soundness suites and parity wait on `demo/document`?** Proof 34 lists that wait for the demo's
  move alone. Proof 12, as amended, makes the comparison `find_outcome_differences`, which lands on
  `feature/demo-document`. Confirm the wait.
- **Q7. Who names the stage rows that the data's list of unreached blocks cites?** Proof 5 requires every unreached
  block on that list to name the stage test that covers it. The data is being written now (`solve_unreached.mjs`),
  before those rows exist. Who fixes the names, and does `oracle check` then depend on the rows existing? The feature
  names in this file could be fixed now for that purpose.
- **Q8. Who owns `solve_index` in the reader?** Proof §1 puts it in `tools/oracle_reader`, and the data branch touches
  only `tools/oracle`. I have given it to unit 21.
- **Q9. May the corpus's suite rows land before the data?** `solve_steps.corpus`, `solve_sound.corpus`,
  `single_loop.several_rings` and the corpus's `diff_07` rows need only the committed corpus (traces included), the
  solver and the comparison. Proof 34 makes every suite row wait on the data.
- **Q10. One file, two units?** `terminal_cases` and `layer_links` each hold about two units of logic. Should each file
  take two sequential units (as above), one large unit, or a second file added to the roster?
- **Q11. Where does parity run before the gate exists?** Proof 25 puts it in `test`, `verify` and the gate. The gate is
  node 1's unit 3, not yet started. Does parity land in `test` and `verify` first?
- **Q12. Which unit writes a failure row whose earlier changes are made by callers?** Proof 14 asks every failure row to
  show exactly what changed before it. For some kinds that state is the callers': `broken_wavefront_link` ("the memo
  alone, or the pair's snaps"), `non_adjacent_collapse` ("the layer's earlier events, then both colliders terminated
  and accepted") and `unanchored_merge` ("the memo, and a completion's diagnostic"). I assumed the raising unit tests
  only that its own call changes nothing, and the caller's unit (7, 11, 16 or 18) writes the full row. Confirm.

## What I think should change (recommendations, not amendments)

- **R1.** Move `wavefront_links`, `linked_segment` and `collapse_sides` into `wavefront_member.h`, or a new
  `wavefront_slots.h`, so that `solver_state.h` includes types alone and `wavefront_links.h` holds functions alone.
- **R2.** Give proof §1's `tests/` row one file of stage rows per feature under the one suite entry, and name the
  pun-check file (Q3, Q4).
- **R3.** Add `demo/document`'s `find_outcome_differences` to proof 34's waits for the step and soundness suites and for
  parity (Q6).
- **R4.** Split proof 34's suite row: the corpus's rows wait on the solver and the comparison, and the family rows on
  the data (Q9). The first whole-solve evidence then does not wait on the data.
- **R5.** Type node 5's `held_simultaneity_window` as `simultaneity_window_length`, the one form that events 22's seven
  call sites pass. This is optional, and it is a node 5 header change.
- **R6.** State in proof 32, or in the roadmap's SSC.D208 line, the tier for a unit whose only change to the environment
  check is a new probe (Q1).
- **R7.** Have the data's list of unreached blocks cite stage rows by the feature names fixed here, and have the gate
  check that each cited row is in the manifest (Q7).
