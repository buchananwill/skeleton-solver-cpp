---
title: "Boundary and Public Types: Fixed Design Decisions"
type: decision-spec
area: core
status: implementing
date: 2026-12-18
part_of: [standalone-solver-roadmap.md]
---

# Boundary and Public Types

This spec traverses node 6, Boundary and public types, of the [roadmap](./standalone-solver-roadmap.md), under the
[scope spec](./standalone-solver-scope-decisions.md) ("scope n"). It builds what happens to a caller's loops before the
solver sees them, from the environment check to the loop relations, with every refusal a value, the public types and
helpers that go with it, and the oracle data that makes the exit, "every refusal kind and every boundary result matches
the oracle", measurable. It fixes declarations (§1) and behaviour (§2), without function bodies. The user lifted
SSC.D102's limit for this node (SSC.D144). [Headless demo](./headless-demo-decisions.md) is "node 4 n",
[numeric foundation](./numeric-foundation-decisions.md) "node 5 n", the [oracle](./oracle-decisions.md) "oracle n",
[foundation](./foundation-decisions.md) "foundation n", and `DIFF-nn` a row of the
[retirement spec](./reference-retirement-decisions.md) or [register](./difference-register.md). Upstream is read at
`206b78d9c5604c3f42eea67ad9ea30da7d26be00`, under `packages/core/src/straight-skeleton`. *(interpretation)* marks this
writer's reading of the TypeScript or an approved text, *(inferred)* a reading not run, and *(unmeasured)* what was not
tried; nothing here was run.

## 1. Type Roster

```text
solver/include/skeleton_solver/   declarations alone; no floating-point arithmetic (scope 30)
  hole.h                          hole, exactly as scope §1
  solve_options.h                 solve_options, exactly as scope §1
  canonical_polygon.h             canonical_vertex_index, removed_vertex_count, pinned_vertex_count,
                                  pinned_under_floor_count, canonical_polygon
  canonicalise_for_solve.h        canonicalise_outcome, canonicalise_for_solve
  normalisation_conversions.h     the six conversions across a normalisation
  diagnostic_blocking.h           is_blocking, exactly as scope §1
  skeleton_hole_count.h           count_skeleton_holes
solver/src/                       boundary, boundary_settings, input_checks, loop_winding, weight_door, canonicalisation,
                                  skeleton_normalisation, loop_maps, loop_relations, outline_rules, ring, refusal:
                                  each {h,cpp}; and one .cpp per public header above that declares a function
solver/CHANGELOG.md               one line under `### API changes` naming the new headers and functions
tests/                            boundary_tests.cpp (add_boundary_tests in suites.h)
tests/oracle/boundary/            index.txt, <family>/<name>.boundary
tools/oracle_reader/              gains the reader of tests/oracle/boundary (node 4 14)
tools/oracle/                     boundary_corpus.mjs, boundary_record.mjs, boundary_format.mjs
```

**Public, in namespace `skeleton_solver`.** `hole`, `solve_options` and `is_blocking` are scope §1's, repeated for the
header that holds each.

```cpp
struct hole { std::span<vector2 const> vertices; std::span<double const> weights; };   // hole.h; empty: all ones
struct solve_options { std::span<double const> weights; std::span<hole const> holes;  // solve_options.h
                       std::optional<perceptual_floor_length> perceptual_floor;
                       std::optional<noise_floor_length> noise_floor;
                       winding_policy winding{winding_policy::normalise}; };
[[nodiscard]] bool is_blocking(diagnostic_kind kind);                                    // diagnostic_blocking.h
// canonical_polygon.h: canonicalisation.ts CanonicalPolygon
using canonical_vertex_index = strong_value<struct canonical_vertex_index_tag, int>;
using removed_vertex_count = strong_value<struct removed_vertex_count_tag, int>;
using pinned_vertex_count = strong_value<struct pinned_vertex_count_tag, int>;
using pinned_under_floor_count = strong_value<struct pinned_under_floor_count_tag, int>;
struct canonical_polygon
{
    std::vector<vector2> vertices;                                    // the survivors, in input order
    removed_vertex_count removed{};
    double max_deviation{};                                           // the largest discarded; 0 when none
    std::vector<std::optional<canonical_vertex_index>> index_remap;   // by input vertex; empty optional: removed
    pinned_vertex_count pinned{};
    pinned_under_floor_count pinned_under_floor{};
};
// canonicalise_for_solve.h: boundary-stage.ts canonicaliseForSolve
using canonicalise_outcome = std::variant<canonical_polygon, input_refusal>;
[[nodiscard]] canonicalise_outcome canonicalise_for_solve(
    std::span<vector2 const> vertices, std::span<double const> weights = {},
    std::optional<perceptual_floor_length> perceptual_floor = {});  // vertices returned in unit space, as upstream
// normalisation_conversions.h: normalisation.ts, by the same names
[[nodiscard]] vector2 normalise_position(normalisation across, vector2 caller_position);
[[nodiscard]] vector2 denormalise_position(normalisation across, vector2 unit_position);
[[nodiscard]] double normalise_length(normalisation across, double caller_length);
[[nodiscard]] double denormalise_length(normalisation across, double unit_length);
[[nodiscard]] double normalise_area(normalisation across, double caller_area);
[[nodiscard]] double denormalise_area(normalisation across, double unit_area);
// skeleton_hole_count.h: graph-helpers.ts skeletonHoleCount
[[nodiscard]] std::size_t count_skeleton_holes(graph const& solved);
```

**Private, in namespace `skeleton_solver::detail`.** Only what more than one file calls is shown (CPS.R72); a file's
own helpers are declared at the top of its `.cpp`.

```cpp
// boundary.h: boundary-stage.ts PreparedBoundary and prepareBoundary
struct prepared_boundary
{
    skeleton_solver::normalisation normalisation;   // the one transform of every loop
    std::vector<loop> loops;                        // the loop table, 0 the outline
    std::vector<loop_map> loop_maps;                // by caller loop
    std::vector<vector2> vertices;                  // unit space, in exterior id order
    std::vector<double> weights;                    // divided by the slowest, in exterior id order
    std::vector<diagnostic> diagnostics;            // per loop, vertices_canonicalised before winding_normalised
    perceptual_floor_length perceptual_floor;       // the resolved floor, which the solve reads (SSC.D191)
};
using boundary_outcome = std::variant<prepared_boundary, input_refusal>;
[[nodiscard]] boundary_outcome prepare_boundary(std::span<vector2 const> outline, solve_options options);
inline constexpr std::size_t max_input_vertices = std::size_t{1} << 20;   // input_checks.h: DIFF-05's bound
// refusal.h: input-refusal.ts InputRefusalPlace
struct refusal_place { std::optional<loop_index> loop; decltype(input_refusal::index) index; };
[[nodiscard]] input_refusal make_refusal(refusal_kind kind, refusal_place place = {});
// boundary_settings.h: the resolved options
struct boundary_settings { perceptual_floor_length perceptual_floor; noise_floor_length noise_floor; winding_policy winding{}; };
[[nodiscard]] perceptual_floor_length resolve_perceptual_floor(std::optional<perceptual_floor_length> given);
[[nodiscard]] bool is_valid_perceptual_floor(perceptual_floor_length floor);
[[nodiscard]] boundary_settings resolve_settings(solve_options options);
[[nodiscard]] bool has_valid_floors(boundary_settings settings);
// input_checks.h: the caller's loops and the checks before any geometry
[[nodiscard]] bool is_within_input_bounds(std::span<vector2 const> outline, std::span<hole const> holes);
[[nodiscard]] std::vector<caller_loop> list_caller_loops(std::span<vector2 const> outline, solve_options options);
[[nodiscard]] std::optional<input_refusal> find_unsolvable_loop_refusal(std::span<caller_loop const> caller_loops);
// ring.h: arithmetic around a ring
using ring_size = strong_value<struct ring_size_tag, std::size_t>;
inline constexpr std::size_t minimum_ring_size = 3;
[[nodiscard]] std::size_t get_previous_index(std::size_t index, ring_size count);
[[nodiscard]] std::size_t get_next_index(std::size_t index, ring_size count);
[[nodiscard]] segment get_ring_edge(std::span<vector2 const> ring, std::size_t index);   // from vertex `index` to the next
// weight_door.h: weightsAtTheDoorForLoops and weightChangeVertexIndices
struct caller_loop { std::span<vector2 const> vertices; std::span<double const> weights; loop_index loop; };
using door_outcome = std::variant<std::vector<std::vector<double>>, input_refusal>;      // each loop's divided weights
[[nodiscard]] door_outcome pass_weight_door(std::span<std::vector<vector2> const> unit_loops,
                                            std::span<caller_loop const> caller_loops, perceptual_floor_length floor);
[[nodiscard]] std::vector<input_vertex_index> find_weight_change_vertices(std::span<double const> weights);
// skeleton_normalisation.h: makeSkeletonNormalisation over the loops concatenated, and normalisePolygon
[[nodiscard]] normalisation make_normalisation(std::span<std::span<vector2 const> const> loops);
[[nodiscard]] std::vector<vector2> normalise_ring(std::span<vector2 const> ring, normalisation across);
// canonicalisation.h: canonicalisePolygon
[[nodiscard]] canonical_polygon canonicalise_polygon(std::span<vector2 const> ring, noise_floor_length floor,
                                                     std::span<input_vertex_index const> pins);
// loop_maps.h: the loop table and buildLoopMap
enum class winding_reversal { kept, reversed };
// where edge `edge` of an m-ring goes when the ring is reversed: (m - 2 - edge) mod m
[[nodiscard]] std::size_t mirror_edge_index(std::size_t edge, ring_size count);
[[nodiscard]] std::vector<loop> build_loop_table(std::span<std::vector<vector2> const> wound_rings);
[[nodiscard]] loop_map build_loop_map(std::span<std::optional<canonical_vertex_index> const> index_remap,
                                      int wound_count, exterior_id start, winding_reversal reversal);
// loop_winding.h: boundary-stage.ts, canonicalisation and winding
enum class loop_set { single, holed };
struct wound_loop { std::vector<double> weights; std::vector<std::optional<canonical_vertex_index>> index_remap; winding_reversal reversal{}; };
struct wound_loops { std::vector<std::vector<vector2>> rings; std::vector<wound_loop> loops; std::vector<diagnostic> diagnostics; };
using wound_outcome = std::variant<wound_loops, input_refusal>;
[[nodiscard]] loop_set find_loop_set(std::size_t loop_count);
[[nodiscard]] wound_outcome wind_loops(std::span<std::vector<vector2> const> unit_loops,
                                       std::span<std::vector<double> const> door_weights, boundary_settings settings);
// loop_crossing.h: polygon-decomposition.ts
struct loop_crossing { first_edge_index first; second_edge_index second; };    // CrossingPoint's two edges
[[nodiscard]] bool is_crossing_away_from_ends(segment first, segment second, perceptual_floor_length floor);
[[nodiscard]] std::optional<loop_crossing> find_first_crossing(std::span<vector2 const> ring,
                                                               perceptual_floor_length floor);
// loop_relations.h: skeleton-loops.ts
enum class loop_conflict_kind { self_crossing, degenerate_hole, crossing, contact, hole_outside_outline, hole_inside_hole };
struct loop_conflict { loop_conflict_kind kind{}; std::vector<loop_index> loops; };
[[nodiscard]] std::optional<loop_conflict> find_loop_conflict(std::span<std::vector<vector2> const> loops,
                                                              perceptual_floor_length floor);
[[nodiscard]] bool is_degenerate_ring(std::span<vector2 const> ring, perceptual_floor_length floor); // isDegenerateHole
// outline_rules.h: DIFF-02, DIFF-03 and DIFF-66 on a single loop
[[nodiscard]] std::optional<refusal_kind> find_outline_refusal(std::span<vector2 const> outline,
                                                               perceptual_floor_length floor);
```

**`tools/oracle_reader`, in namespace `skeleton_solver_oracle`.** Public types are returned and never copied (node 4
14); `case_input` and `case_name` are node 4's.

```cpp
using family_name = strong_value<struct family_name_tag, std::string>;
enum class outline_predicate { crossing, degenerate, zero_perimeter, contact };      // in this order
struct blocking_entry { skeleton_solver::diagnostic_kind kind{}; bool blocking{}; };
struct corpus_outline_entry { std::string case_id; std::vector<outline_predicate> holding; };
struct boundary_case_entry { family_name family; case_name name; };
struct boundary_index { std::vector<blocking_entry> blocking; std::vector<corpus_outline_entry> corpus_outlines;
                        std::vector<boundary_case_entry> cases; };
struct boundary_result { skeleton_solver::normalisation normalisation; std::vector<skeleton_solver::loop> loops;
                         std::vector<skeleton_solver::loop_map> loop_maps;
                         std::vector<skeleton_solver::vector2> unit_vertices; std::vector<double> weights;
                         std::vector<skeleton_solver::diagnostic_kind> diagnostics;
                         std::vector<outline_predicate> outline; };                 // outline: single loop only
struct boundary_record { case_input input; std::variant<boundary_result, skeleton_solver::input_refusal> outcome;
                         std::optional<skeleton_solver::canonicalise_outcome> for_solve; };  // single loop only
[[nodiscard]] read_result<boundary_index> read_boundary_index(std::string_view text);
[[nodiscard]] read_result<boundary_record> read_boundary_case(std::string_view text);
[[nodiscard]] std::string make_boundary_case_path(boundary_case_entry const& entry); // relative to tests/oracle
```

**`tools/oracle`, in TypeScript's notation**

```ts
// was: no boundary, the exports of boundary-stage, skeleton-loops, polygon-decomposition, planar-geometry,
// canonicalisation and diagnostic-kinds
export interface Upstream { core: object; probe: object; fixtures: object; sweep: object; numeric: object; boundary: object }
export interface BoundaryCase { family: string; name: string; vertices: Vector2[]; options: SolveSkeletonOptions }
export function gatherBoundaryCases(upstream: Upstream): BoundaryCase[];                // boundary_corpus.mjs
export function recordBoundaryCase(upstream: Upstream, item: BoundaryCase): BoundaryRecord; // boundary_record.mjs
export function formatBoundaryCase(record: BoundaryRecord): string;                     // boundary_format.mjs
export function formatBoundaryIndex(upstream: Upstream, cases: readonly BoundaryCase[]): string;
export function parseBoundaryCase(text: string): BoundaryRecord;                        // shares no code with format
```

```text
tests/oracle/boundary/index.txt              in oracle §1's notation
  skeleton_boundary_index 1                  then oracle index.txt's upstream, runtime and compiler lines
  blocking <diagnostic_kind> <flag>          * all 13 of scope §1, in its order
  corpus_outline <suite> <name> <count> (crossing|degenerate|zero_perimeter|contact)*   * only where count > 0
  cases <count>
  case <family> <name>                       *
  end
tests/oracle/boundary/<family>/<name>.boundary
  skeleton_boundary 1
  loops ... option winding ...               a case file's input records, as oracle §1
  outcome refused <refusal_kind> <loop>|- (vertex <i>|edge <i>|-)
  outcome prepared                           then, as a case file spells them:
  normalisation ...  loop_table ...  loop_span ...  vertex_to_node ...  edge_to_edge ...  reversed ...
  unit_vertex <id> <x> <y>                   * in exterior id order
  exterior_weights <numbers>
  diagnostics <count>, then diagnostic <i> <diagnostic_kind>                  *
  outline <count> (crossing|degenerate|zero_perimeter|contact)*                single loop only
  for_solve refused <refusal_kind> <loop>|- (vertex <i>|edge <i>|-)           single loop only, or the three below
  for_solve solved <vertex count> <removed> <max deviation> <pinned> <pinned under floor>
  for_solve_vertex <i> <x> <y>               *
  for_solve_remap <ids, a removed vertex as ->
  end
```

## 2. Decisions / Specification

### What is this node's

1. **This node owns the boundary stage and the public pieces around it**, and the rest go elsewhere:

   | Upstream | Node |
   |---|---|
   | `prepareBoundary` and all it calls; `canonicaliseForSolve`; the six conversions of `normalisation.ts`; `isBlockingDiagnosticKind`; `skeletonHoleCount`; the refusals of DIFF-02 to DIFF-06 and DIFF-66 | 6 |
   | `initBoundingPolygon` with its `loop-table` and `weight-count` refusals, `adjacentExteriorEdge`, `loopOfExteriorEdge`, `loopNeighbours`, denormalising graphs and snapshots, the solve entries and their results | 7 |
   | `findLoopConflict` and `LoopConflict` as public names, `groupLoopsByNesting` (DIFF-20) | 13's sanitiser (§3) |

2. **`solver/` gains §1's public headers, for DIFF-35, DIFF-36, CAP-07 and CAP-08, and `refusal_kind` gains
   `extent_out_of_range` (decision 44), after which node 4's change is that its refusal-kind names include it**. The
   changelog lists the headers with no output change and the kind as an addition, the version stays `0.1.0-dev`, and
   the smoke includes each new header.
3. **A new free function has a new header and source pair** (CPS.R6, CPS.R9, CPS.R10), so the widely included
   `diagnostic.h` and `normalisation.h` stay declarations of types alone.
4. **The pun check covers every struct and parameter list of §1** (scope 68, CPS.R70, foundation 23), the public ones
   in this node and the reader's beside them; `canonical_polygon`'s three counts are typed for that reason.

### Refusals

5. **Every refusal is a value**: `prepare_boundary` and `canonicalise_for_solve` return an `input_refusal` and never
   throw, assert, abort or write output (scope 13, 14, SSC.F40, DIFF-01). The first rule broken stops the stage, as
   upstream's throw does, and nothing after it runs.
6. **Upstream's ten kinds** (`types.ts` `SkeletonInputRefusalKind`) go as follows, loop and index being upstream's:

   | Upstream kind | Raised in `boundary-stage.ts` | C++ | Loop | Index |
   |---|---|---|---|---|
   | `too-few-vertices` | `loopSolvabilityComplaint`, via `assertLoopIsSolvable` | `too_few_vertices` | the loop | none |
   | `non-finite-vertex` | `nonFiniteVertexComplaint` | `non_finite_vertex` | the loop | vertex |
   | `weight-count` | `resolveWeightArray`, inside `refuseInLoop` | `weight_count` | the loop | none |
   | `weight-not-finite-positive` | `assertWeightsAreFinitePositive`, inside `refuseInLoop` | `weight_not_finite_positive` | the loop | edge |
   | `weight-ratio` | `assertWeightRatioIsInContract`, outside any loop | `weight_ratio` | none (DIFF-18) | none |
   | `weight-change-without-corner` | `assertWeightsChangeOnlyAtVisibleCorners`, inside `refuseInLoop` | `weight_change_without_corner` | the loop | vertex |
   | `mis-wound-loop` | `prepareBoundary`'s winding pass | `mis_wound_loop` | the loop | none |
   | `loop-conflict` | `prepareBoundary`: the degenerate hole under `as_given`, and `findLoopConflict` | `loop_conflict` | the first loop the conflict names | none |
   | `loop-table` | `graph-helpers.ts` `validatedLoops` | not reachable (decision 7) | | |
   | `holes-on-legacy-entry` | `solve-entry.ts` `runAlgorithmV5` | not ported (DIFF-10) | | |

7. **`loop-table` has no C++ kind**: upstream raises it only in `initBoundingPolygon` for a table a direct caller
   passes, the solve always hands it the boundary's own table, and this library has no public graph construction, so
   no caller data reaches it *(interpretation of scope §1, which omits the kind, and of DIFF-39)*. Node 7's graph
   construction takes `prepared_boundary`'s table, whose tiling decision 35 makes an invariant.
8. **The library's own kinds carry these places**: `self_intersecting`, `outline_touches_itself` and
   `outline_without_area` name loop 0 and no index, as upstream's `loop-conflict` names its loop alone; `invalid_option`,
   `input_too_large`, `unsupported_floating_point_environment` and `extent_out_of_range` (decision 44) name neither.
9. **`detail` is one fixed sentence per kind, built with no stream, locale or `printf`** (scope 20, DIFF-12), and its
   wording is patch (scope 74). `extent_out_of_range`'s is "The extent of the loops cannot be scaled into the unit
   square."
10. **The stage runs in this order, each step only if every step before it passed**:
    1. the environment check (DIFF-06);
    2. the options (DIFF-04);
    3. the size (DIFF-05);
    4. per loop in loop order, its vertex count, then its first non-finite vertex;
    5. the normalisation of every loop together;
    6. the weight door: every loop's weight count, then every loop's positivity, then the global ratio, then each loop's
       corner test;
    7. per loop in loop order, canonicalisation, then winding, with its `as_given` refusals;
    8. the loop table and loop maps, then, with holes, the loop relations;
    9. the extent refusal (decision 44);
    10. with no holes, the outline rules (DIFF-02, DIFF-03, DIFF-66).

    Steps 4 to 8 are upstream's `prepareBoundary` in order; what reads the floor follows the option check, and step 10
    follows every refusal upstream makes, so an input upstream refuses keeps upstream's refusal (DIFF-03).

### Environment, options and size

11. **The environment check is the first act** (foundation 11) of `prepare_boundary` and `canonicalise_for_solve`,
    whose bits the oracle pins: `detail::is_fp_environment_supported` false is `unsupported_floating_point_environment`.
12. **An invalid option is a perceptual floor that is not finite and positive, or a noise floor that is not finite and
    at least zero** (DIFF-04), in both entries *(interpretation: upstream's text makes a zero noise floor its supported
    "exact identity", so zero stays valid; a negative or NaN one, which upstream reads as zero, is meaningless)*.
13. **The defaults are upstream's** (`solve-entry.ts` `solveSkeletonObserved`): the perceptual floor is
    `default_perceptual_floor` when absent, the noise floor is the perceptual floor when absent, and winding is
    `normalise`. An empty weight span is all ones, as `weightsAreOmitted` reads an empty array.
14. **An input is too large when its loops, or its vertices summed over every loop, exceed `max_input_vertices`, 2^20**
    (DIFF-05), counted in `std::size_t` with no wrap, before anything is copied (CSAFE.R23). This spec chose it: it
    leaves 2,048 `int` ids per input vertex, against the corpus's 355 edges at most, and its test allocates 16 MB.

### Vertex checks and the weight door

15. **The vertex checks run per loop, count then finiteness, before normalisation** (`assertLoopIsSolvable`), with the
    caller's own index, so a hole's non-finite vertex is not reported before an earlier loop's short count.
16. **The weight door reads each loop's weights against its caller vertex count**, and checks the counts of every loop
    before the positivity of any (`weightsAtTheDoorForLoops`): a hole with the wrong count is refused as `weight_count`
    although the outline has a weight of 0.
17. **Positivity refuses `!is_finite(w) || w <= 0`**, the first offending edge of the loop, so -0 and NaN are refused.
18. **The ratio scans every loop's weights concatenated, from index 0, with strict `<` for the slowest and `>` for the
    fastest**, and refuses where `fastest / slowest > max_weight_ratio(floor)`, so a ratio equal to the bound passes.
19. **The corner test compares the caller's weights, and the pins compare the divided ones**, as upstream writes them:
    a vertex whose incoming and outgoing caller weights differ is refused where `std::fabs(cross(outgoing, incoming))`
    is below `min_weight_turn_sine(floor, |incoming - outgoing| / slowest)`, each a `make_basis` within the loop's own
    wraparound, and `slowest` the `minimum_of` every loop's weights.
20. **The weights are divided by that one `slowest`**, and a vertex is pinned where its two divided weights differ.
    Worked example: caller weights (2, 4, 6, 2) divide to (1, 2, 3, 1), and the pins are vertices 1, 2 and 3, vertex 0
    being between edges 3 and 0, both 1.

### Normalisation

21. **One normalisation covers every loop, concatenated in loop order** (`makeSkeletonNormalisation`): the bounds
    start at the first vertex and move on strict comparisons, keeping the first of ±0 (DIFF-30); the centre is
    `min * 0.5 + max * 0.5` per axis; the side is the `maximum` of the two spans.
22. **The exponent is called only on a usable side**: a side not finite or below `smallest_normal_double` gives the
    identity with `degenerate_extent`, and only otherwise is `nearest_exponent` called, keeping node 5 19's domain. An
    exponent outside -1022 to 1022 gives the same identity; else the scales are `power_of_two(-exponent)` and
    `power_of_two(exponent)`. No vertex at all, which only `canonicalise_for_solve` can reach, is the identity at (0, 0).
23. **A position is carried in as `(p - centre) * to_unit` and out as `p * from_unit + centre`, a length by one product
    and an area by two in turn**, in guarded sources (scope 28, CSAFE.R15), which keeps the product unfused.
24. **The conversions are public, as upstream's are** (CAP-07), and check nothing, as upstream's do.

### Canonicalisation

25. **Each loop is canonicalised alone, in unit space, at the noise floor, with its own pins** (`canonicalisePolygon`):
    while more than three vertices remain, the unpinned vertex of least `distance_to_supporting_line` from the chord of
    its two neighbours is found by strict `<` from +infinity, the lowest index winning a tie, and it is removed only if
    `deviation < floor`, else the loop stops.
26. **The loop is bounded by the ring's size** (CSAFE.R24), and a NaN deviation is never chosen.
27. **The report is upstream's**: the removed count, the `maximum` discarded deviation, the remap, the number of
    distinct pins, and the pins still under the floor by strict `<`, and a loop that lost vertices adds one
    `vertices_canonicalised`. The weights follow the remap, a survivor taking the weight of the edge it starts
    (`remapWeightsThroughCanonicalisation`).
28. **A pin outside the ring cannot arise**, since pins come from the loop's own weights; DIFF-40's error stays with
    whichever later node first takes pins from caller data *(interpretation)*.

### Winding

29. **The outline is wound clockwise and each hole widdershins, by `is_clockwise` on the canonical ring** (node 5),
    which is `signed_area < 0`. Worked example: (0, 0), (0, 1), (1, 1), (1, 0) has area -1, so as an outline it is kept
    and as a hole it is reversed.
30. **Under `normalise` a loop wound the other way is reversed**, with its weights, and adds one `winding_normalised`
    after its `vertices_canonicalised`.
31. **Under `as_given` with holes, a loop wound the other way is refused**: a hole is `loop_conflict` first if
    `is_degenerate_ring` holds of it, as its sign cannot be trusted, and any loop is otherwise `mis_wound_loop`. A
    single loop under `as_given` is solved as given and never refused for its winding.
32. **Reversing an `m`-ring sends vertex `j` to `m - 1 - j`, and edge `j` takes the weight of edge `(m - 2 - j) mod m`**
    (`reverseWeights`). Worked example: weights (a, b, c, d) reverse to (c, b, a, d).

### The loop table and the loop maps

33. **The loop table holds the outline first, then each hole in the caller's order**, each loop's start being the sum
    of the counts before it, so the outline's ids are a single-loop solve's.
34. **A loop map is upstream's `buildLoopMap`**: a survivor maps to `start` plus its solved index; a caller edge maps
    to the edge leaving its start vertex or, where that vertex was removed, the edge leaving the nearest survivor before
    it, cyclically; a reversed loop sends solved vertex `c` to `m - 1 - c` and edge `c` to `(m - 2 - c) mod m`. Worked
    example: the outline (0, 0), (1, 0), (1, 1), (0, 1), reversed, has `vertex_to_node` (3, 2, 1, 0), `edge_to_edge`
    (2, 1, 0, 3) and `reversed` true; caller edge 0, from (0, 0) to (1, 0), is solved edge 2, from (1, 0) to (0, 0).
35. **Every prepared boundary holds these invariants**: the table tiles `0` to `n - 1` contiguously with no loop below
    three; each map's nodes and edges lie in its loop's span; no two caller vertices share a node; the weights are
    finite, at least 1, with least exactly 1.
36. **The maps run caller to solved, and the library adds no inverse** (DIFF-42): a caller inverts `loop_map` for
    CAP-06's other direction *(interpretation)*. Self-intersection being refused, DIFF-43's absent maps have no case.

### The loop relations and the outline rules

37. **With holes, the loop relations are upstream's `findLoopConflict` on the solved loops at the perceptual floor**:
    a loop's first self-crossing by `find_first_crossing`, then a degenerate hole, then two loops' edges that cross,
    then edges in contact, a loop with itself where they share no vertex, then a hole outside the outline, then a hole
    inside a hole, each in upstream's loop and edge order.
38. **Each relation is built from node 5's primitives as upstream writes it**: crossing is `intersect_segments` with
    `is_endpoint_touch` on both edges, each length a `hypotenuse`; contact is the `minimum_of` four
    `distance_to_segment` in upstream's order, strictly below the floor; degenerate is
    `std::fabs(signed_area) < degenerate_area_bar(floor, ring_perimeter)`; nesting tests vertex 0 by
    `is_point_in_polygon`.
39. **With no holes, the outline rules run on the prepared outline, in this order**: `find_first_crossing` finds a
    crossing, `self_intersecting` (DIFF-02); `is_degenerate_ring` holds or the perimeter is zero,
    `outline_without_area` (DIFF-03, DIFF-66); `find_loop_conflict` of the outline alone finds contact,
    `outline_touches_itself` (DIFF-03). The order is `findLoopConflict`'s own.
40. **A zero perimeter stands for DIFF-66's coincident points** *(interpretation: the register gives no predicate, and
    canonicalisation leaves three of three or four coincident points, whose area rule is `0 < 0`)*.
41. **A holed input meets no outline rule** *(interpretation: DIFF-02 and DIFF-03 describe inputs with no holes, and
    upstream's relations already refuse a holed input's crossing or pinched outline)*.

### Extent: the user's ruling (SSC.D147, 2026-12-18)

42. **Every square of the extreme-extent issue reaches the stage with `degenerate_extent` set** *(inferred from
    `makeSkeletonNormalisation`)*: half side 4.4e307 has side 8.8e307 and exponent 1023, above the ceiling of 1022; half
    side 1e308 has an infinite side; side 1e-310 is subnormal. Upstream solves each in caller space.
43. **The stage refuses all three at step 9 of decision 10, before its outline rules**, so 1e308 is
    `extent_out_of_range` and not `self_intersecting`, 1e-310 is `extent_out_of_range` and not `outline_without_area`,
    and 4.4e307 never reaches node 7, where upstream fails a step.
44. **A prepared boundary whose normalisation has `degenerate_extent` set and a side that is not zero is refused as
    `extent_out_of_range`** (SSC.D97, ruled option A by SSC.D147), a kind appended to `refusal_kind` with no loop and no
    index. It is checked after the refusals of steps 1 to 8, which keep upstream's kind, and before the outline rules, so an
    input that only the outline rules refuse, such as the extreme-extent squares, is refused as `extent_out_of_range`;
    that displacement is the deviation DIFF-68 records. It applies to a single loop and to holes alike. A zero side stays DIFF-66's. It is deviation DIFF-68, and scope §1
    and scope 21 are amended for it. The ruling moves only inputs that upstream solves in a space its tolerances were
    not made for; solving them by another scaling would move every input near the limits.

### Public helpers

45. **`canonicalise_for_solve` is upstream's `canonicaliseForSolve` with the library's three front checks** (DIFF-35):
    the environment, the floor (decision 12) and the size (decision 14); then, with no count or finiteness check, the
    vertices normalised alone, the weight door for loop 0 only when weights are given, and `canonicalise_polygon` at the
    perceptual floor with the weight-change pins. Its vertices are in unit space, as upstream's are.
46. **`is_blocking` is false for exactly `winding_normalised`, `vertices_canonicalised`, `coaxial_completion`,
    `causality_violation` and `holed_unculled_self_loop`** (`diagnostic-kinds.ts` `INFORMATIONAL_DIAGNOSTIC_KINDS`, less
    `self-intersecting`, which scope §1 lacks), by a switch over every enumerator with no `default`, so a new kind fails
    to compile until it is classed (CAP-08). Worked example: `step_failure` is blocking, `winding_normalised` is not.
47. **`count_skeleton_holes` is one fewer than the graph's loops, and 0 for none** (DIFF-36), returned as a
    `std::size_t` because it is a count of a container's elements (CPS.R30).

### The contract over node 5

48. **Node 6 reimplements no primitive** (node 5 1): every arithmetic, predicate and sort it needs is node 5's, and a
    missing one goes back to node 5's spec rather than into this node.
49. **Each body keeps upstream's operations, order and comparisons** (CSAFE.R16, node 5 5, node 5 6): `Math.min` of a
    list is `minimum_of`, `Math.max` of two is `maximum`, `??` is `value_or`, and a comparison written out stays
    written out and is never negated.
50. **Every definition that computes is in a guarded `.cpp`**, and §1's headers hold declarations (scope 28, 30).

### Style

51. **The C++ follows the cpp-style and cpp-safety skills**: helpers in `detail`, declared atop their `.cpp` or in an
    internal header (CPS.R72, CSAFE.R13); no raw pointer where a reference, span or value fits (CPS.R73); parameters by
    value unless copying allocates (CPS.R74), so `solve_options`, `normalisation` and strong values by value and
    `graph` by reference to const; open structs and free functions (CPS.R67); two-member enums for modes, never a
    `bool` parameter (CPS.R28), hence `winding_reversal`; caller data checked first and failures returned as outcomes
    (CSAFE.R22), every conversion checked (CSAFE.R23) and every geometric loop bounded (CSAFE.R24).
52. **`prepared_boundary` owns everything it holds** (scope 16, CSAFE.R1): no view into the caller's input survives.

### Oracle data

53. **Node 3's exporter writes and checks the boundary data through its two operations** (oracle 52, SSC.D70), under
    first lines of its own (oracle 32), with oracle 23 to 31's text rules. Export removes what the boundary index no
    longer names, and the reader refuses what oracle 31 and node 4 9 refuse.
54. **Upstream computes every expectation** (CT.R4): `prepareBoundary`, `canonicaliseForSolve`, `findFirstCrossing`,
    `isDegenerateHole`, `ringPerimeter`, `findLoopConflict` and `isBlockingDiagnosticKind`. The exporter restates only
    `solveSkeletonObserved`'s three defaults, which decision 56 proves against the solve, and decision 44's refusal.
55. **The families supply what the corpus lacks** (oracle 52: one refusal kind of eight, no reversed loop, no
    `as_given`), from integers and upstream's own constants:

    | Family | Contents |
    |---|---|
    | `vertex_checks` | 0, 1 and 2 vertices; NaN and both infinities in x and in y at the first, a middle and the last vertex; each on the outline and on a second hole; a short count before a non-finite vertex |
    | `weight_door` | short and long counts per loop; a hole's count after the outline's 0; 0, -0, -1, NaN and both infinities on outline and hole; the ratio at the bound and one ulp either side, across loops, at three floors; a turn sine at the bar and one ulp either side, at a hole's vertex 0; caller weights that differ but divide equal |
    | `winding` | an outline and up to two holes, each wound either way, weighted and not, under both policies; a single loop wound widdershins under `as_given`; a degenerate hole wound clockwise under `as_given` |
    | `loop_conflicts` | each of the six kinds, its first loop the outline and a later hole, after removals and after reversal |
    | `canonicalisation` | collinear samples, a staircase above the floor as a run, pins under weights, a ring held at three, equal deviations, noise floors 0 and above and below the perceptual floor |
    | `normalisation` | sides at 2^-1022 and 2^1022 and the next doubles out (2^1022 and the next double out are prepared), node 5's thresholds either side, ±0 coordinates, a 1e15 translation, an extent on one axis |
    | `extent` | the issue's three squares, each refused as `extent_out_of_range`; a square of side 2^1022 that is prepared, and the two sides either side of the first that sets `degenerate_extent`, about 2^1022.5 because the exponent is the rounded log, the lower prepared and the higher refused; a zero side, left to DIFF-66; an extent refusal beside a holed input's crossing, where the crossing is the refusal; a holed input of half side 4.4e307 with no conflict, refused |
    | `options` | perceptual floors 0, -1, NaN, infinity, 1e-300 and 0.5; noise floors -1, NaN and infinity |
    | `outline_rules` | a figure eight, a pinch, near contact one ulp either side of the floor, a zero-area triangle, three and four coincident points |
    | `roster_reversed` | the 93 roster cases with every loop reversed under `normalise`, and the 21 holed ones again under `as_given` |

56. **The export fails unless the data proves itself**: every upstream kind of decision 6 but the two that decision 7
    and DIFF-10 retire is refused, with each loop and index form that the kind admits; every conflict kind fires, by
    `findLoopConflict` observed on the case; an outline and a hole are reversed; a pinned vertex survives where it would
    have been removed; `degenerate_extent` is set, and `extent_out_of_range` is the kind of each `extent` row that sets it; every refusal equals what `solveSkeleton` throws; and every prepared
    case's normalisation, maps and weights equal `solveSkeleton`'s where it returns maps.
57. **The index lists each corpus case whose prepared outline meets an outline predicate**, so a corpus row that a
    deviation changes is named for it, and holds upstream's classification of the 13 kinds.
58. **About 2 MB is committed** *(unmeasured)*, by an estimate of 900 cases of under 2 KB and the reversed rosters; if
    the export exceeds 4 MB the lead puts its size to the user before it is committed, as SSC.D113 did for node 5.

### Tests and tiers

59. **The suite is `skeleton.boundary`**, with one row per case or table entry (CT.R3), comparing by bits, a refusal by
    kind, loop and index alone:

    | Test | Rows | Asserts |
    |---|---|---|
    | `corpus.<id>` | the 1,071 cases | the refusal, or the case's normalisation, loop table, maps, exterior weights and hole count, `denormalise_position` of each unit vertex against the exterior node of that id, and the boundary's diagnostics as the case's leading ones, with neither kind later |
    | `oracle.<id>` | the boundary cases no deviation touches | the whole record, unit vertices included |
    | `diff_02.<id>`, `diff_03.<id>`, `diff_04.<id>`, `diff_66.<id>`, `diff_68.<id>` | the cases, corpus ones included, that the record's options or outline predicates place under that row | the deviation's refusal with decision 8's places |
    | `for_solve.<id>` | the single-loop boundary cases | `canonicalise_for_solve` against the record |
    | `blocking.<kind>` | 13 | `is_blocking` against the index |
    | `diff_05.*`, `diff_06.*`, `conversions.*` | hand-written | a loop count, a vertex sum and `canonicalise_for_solve`'s vertices each one over the bound and at it; each non-default rounding mode and flush mode inside `fp_environment_scope` (foundation 13); the six conversions on power-of-two scales, whose results are exact |

60. **Every row that prepares asserts decision 35's invariants and an identical second preparation** (CT.R8, CT.R9).
61. **The extreme-extent issue's test is this node's at the boundary** (node 5 34): decision 44's refusal turns it
    green on all three squares, and the issue is deleted in the commit of the fix that turns it green, with no name in
    the known-red list.
62. **Tests call `prepare_boundary` through its private header** (foundation 13): node 7's solve calls it (CT.R13).
63. **Each unit closes on `verify`'s three presets**, with `test windows_clang_sanitised` as its loop, and the node's
    `gate` runs everything (amended by SSC.D208; [verification](./verification-decisions.md) 4). ~~Was: each unit
    closes on `verify all`, as each computes doubles whose bits the oracle pins.~~ The node exits on `gate` and
    `oracle check`, and completes with `verified_by: [skeleton.boundary]`.

### Order of work

64. **The node runs in three units, in this order**: the exporter's families, index and proof with the committed data;
    then the public headers, the changelog line and the boundary reader; then the C++ stage, helpers and suite, built
    loop by loop in decision 10's order, the normalisation and canonicalisation first.
65. **The units wait as follows, and on nothing else** (SSC.D116):

    | Unit | Waits on |
    |---|---|
    | the exporter's families and data | node 5's vector exporter, merged |
    | the public headers and the reader | node 1's unit 2's first verified loop (SSC.D158) and node 4's first slice, merged, and node 4's change of decision 2 |
    | the C++ stage and suite | node 5's primitives, merged and verified |
    | the node's completion | node 1's gate |

## 3. Deferred (explicitly out of scope)

- `findLoopConflict` and the conflict kinds as public names, assigned to node 13's sanitiser: upstream carries the kind
  only in a refusal's message, and its function throws a `TypeError` on a hole with no vertex, so a total C++ form needs
  a ruling no node 6 caller needs.
- `groupLoopsByNesting` (DIFF-20), assigned to node 13's sanitiser: no capability names it, and the register holds it
  beside that node.
- Graph construction, its loop helpers and denormalising results: node 7 (decision 1).
- Solving extents beyond the normalisation's range: after parity at the earliest (decision 44 refuses them).

## 4. Retirement

- None.
