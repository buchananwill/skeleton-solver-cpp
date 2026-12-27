---
title: "Single-Loop Solver: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-18
part_of: [standalone-solver-roadmap.md]
verified_by: [skeleton.solve_stages, skeleton.solve_steps, skeleton.single_loop]
---

# Single-Loop Solver

This spec traverses node 7, Single-loop solver, of the [roadmap](./standalone-solver-roadmap.md), under the
[scope spec](./standalone-solver-scope-decisions.md) ("scope n"). It builds the two public solves and what they share:
the solver's state, how a step fails without exceptions, the driver, causality and the result. It has two component
specs: [events](./single-loop-events-decisions.md) ("events n"), what happens inside a step, and
[proof](./single-loop-proof-decisions.md) ("proof n"), the data, tests, parity check and demo that make the exit
measurable, "clean single-loop fixtures match bit for bit at every step, and known defects fail by name". Each fixes
declarations (§1) and behaviour (§2), without function bodies. [Numeric foundation](./numeric-foundation-decisions.md)
is "node 5 n", [boundary](./boundary-decisions.md) "node 6 n", [headless demo](./headless-demo-decisions.md) "node 4 n",
[foundation](./foundation-decisions.md) "foundation n" and the [oracle](./oracle-decisions.md) "oracle n". `DIFF-nn` is
a row of the [register](./difference-register.md) or [retirement spec](./reference-retirement-decisions.md).

Upstream was read at `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, under `packages/core/src/straight-skeleton`. The C++
this is written against is node 4's headers on this branch, node 5's draft at `1a9263b` and node 6's headers at
`e001d25`, neither of those two built. *(measured)* is a tally read from the committed oracle by text search on
2026-12-18, *(interpretation)* this writer's reading of an approved text or of the TypeScript,
*(inferred)* a reading not run, and *(unmeasured)* what was not tried. No program of upstream's or of this library's
was run. Decision 4 is the user's ruling (SSC.D186).

## 1. Type Roster

```text
solver/include/skeleton_solver/   solve_skeleton.h, solve_skeleton_stepped.h
solver/src/                       this spec:   solve_skeleton, solve_skeleton_stepped, solve_pipeline, solver_state,
                                               step_failure, step_driver, exterior_graph, edge_queries, graph_edits,
                                               graph_denormalisation, wall_time, causality_check, solve_summary,
                                               public_doubles: each {h,cpp} as it needs, the two public headers staying
                                               in include/; step_input.h (amended by SSC.D464)
                                  events spec: the files its roster lists
solver/CHANGELOG.md               one line under `### API changes`, naming the two headers and saying that holes are
                                  not yet solved
```

**Public, in namespace `skeleton_solver`, exactly as scope §1**

```cpp
[[nodiscard]] solve_outcome solve_skeleton(std::span<vector2 const> outline, solve_options const& options = {});
[[nodiscard]] stepped_solve_outcome solve_skeleton_stepped(std::span<vector2 const> outline,
                                                           solve_options const& options = {});
```

**Private, in namespace `skeleton_solver::detail`.** Only what more than one file calls, or a stage test calls, is shown
(CPS.R72). `[[nodiscard]]` is on every function that returns a value and is omitted here. A comment names the upstream
site.

`solver/src/boundary.h`

```cpp
// boundary.h, node 6's
struct prepared_boundary
{
    skeleton_solver::normalisation normalisation;
    std::vector<loop> loops;
    std::vector<loop_map> loop_maps;
    std::vector<vector2> vertices;
    std::vector<double> weights;
    std::vector<diagnostic> diagnostics;
    perceptual_floor_length perceptual_floor; // was: absent; the resolved floor, which the solve reads
};
```

`solver/src/step_failure.h`

```cpp
// step_failure.h: the throws that stepAlgorithm catches
enum class step_failure_kind
{
    several_rings, broken_wavefront_link, accepted_parent, non_finite_node, unanchored_merge,
    non_adjacent_collapse, no_pair_event, no_triangle_event, no_layer_event, one_bisector_child, step_limit_reached,
    count, // the number of kinds, no failure (amended by SSC.D323)
};
template <typename Value>
using step_result = std::variant<Value, step_failure_kind>;
std::string_view describe_step_failure(step_failure_kind kind); // the diagnostic's detail
// step_failure.cpp (amended by SSC.D323): describe_step_failure is a bounds-checked index into a constexpr array of
// {kind, description} rows, with a static_assert that its size is count, row i holds kind i, no description is empty
// and no two are equal. A value with no row, count included, gets one fixed fallback sentence, and nothing is thrown.
std::optional<diagnostic_kind> find_refusal_diagnostic(step_failure_kind kind); // (amended by SSC.D461)
```

`solver/src/solver_state.h`

```cpp
// solver_state.h: solver-context.ts, its data alone
struct solver_tolerances
{
    perceptual_floor_length floor;
    coaxiality_floor_length lane;
    sine_bar resolution;
};
struct solver_state
{
    skeleton_solver::graph graph;             // unit space
    std::vector<bool> accepted;               // by edge id; as long as graph.edges
    std::vector<wavefront_links> wavefront;   // by edge id; as long as graph.edges
    collision_memo memo;
    solver_tolerances tolerances;
    std::vector<edge_id> step_members;        // step-scope.ts: the step being handled
    std::vector<diagnostic> diagnostics;      // the solve's own reports
};
solver_state make_solver_state(prepared_boundary const& prepared); // makeStraightSkeletonSolverContext
```

`solver/src/exterior_graph.h`

```cpp
// exterior_graph.h: graph-helpers.ts
enum class ring_direction { clockwise, widdershins };              // SkeletonDirection
graph make_exterior_graph(prepared_boundary const& prepared);      // initBoundingPolygon
loop_index find_loop(graph const& solved, exterior_id wall);       // loopOfExteriorEdge
exterior_id get_adjacent_exterior_edge(graph const& solved, exterior_id wall, ring_direction direction);
```

`solver/src/edge_queries.h`

```cpp
// edge_queries.h: the context's readers
enum class edge_rank { exterior, primary, secondary };
edge_id to_edge_id(exterior_id wall);
interior_edge const& get_interior_edge(graph const& solved, edge_id id);
exterior_id get_clockwise_parent(graph const& solved, edge_id bisector);
exterior_id get_widdershins_parent(graph const& solved, edge_id bisector);
double get_weight(graph const& solved, exterior_id wall);          // weightOf
wall_basis get_wall_basis(graph const& solved, exterior_id wall);
vector2 get_source_position(graph const& solved, edge_id id);
ray make_edge_ray(graph const& solved, edge_id id);                // projectRay, projectRayInterior
edge_rank get_edge_rank(graph const& solved, edge_id id);
bool is_reflex(solver_state const& state, edge_id bisector);       // isReflexEdge
bool is_accepted(solver_state const& state, edge_id id);
bool is_live_bisector(solver_state const& state, edge_id id);
```

`solver/src/graph_edits.h`; `find_or_add_node` is shared with node 8, which closes a flat ring with it (amended by
SSC.D275)

```cpp
void add_in_edges(node& receiving, std::span<edge_id const> ids);
void attach_edge(graph& solved, edge_id id, node_id target); // its target and the node's in-edge (amended by SSC.D414)
step_result<node_id> find_or_add_node(graph& solved, vector2 position);            // findOrAddNode, decision 16
step_result<node_id> terminate_edges_at_point(solver_state& state, std::span<edge_id const> ids, vector2 position);
void cross_wire(graph& solved, colliding_edges pair);
void accept_edges(solver_state& state, std::span<edge_id const> ids);
```

`solver/src/wall_time.h`

```cpp
double inward_distance_from_wall(graph const& solved, exterior_id wall, vector2 point);
double distance_to_wall_line(graph const& solved, exterior_id wall, vector2 point);
std::optional<exterior_id> find_dating_wall(graph const& solved, node_id dated);
```

`solver/src/step_input.h`, then `solver/src/step_driver.h`, which includes it (amended by SSC.D461)

```cpp
struct step_input { std::vector<edge_id> members; };               // step_input.h: AlgorithmStepInput
struct step_output                                                 // AlgorithmStepOutput
{
    std::vector<step_input> child_steps;
    std::vector<step_failure_kind> failures;
};
using step_limit = strong_value<struct step_limit_tag, int>;
using step_observer = std::function<void(solver_state const&, std::span<step_input const>,
                                         std::span<step_failure_kind const>)>; // StepBoundaryHook; empty: none
step_limit make_step_limit(graph const& solved);
step_output advance_steps(solver_state& state, std::span<step_input const> inputs); // stepAlgorithm
void accept_closed_faces(solver_state& state);
void apply_step_limit(graph const& solved, int steps_taken, step_limit limit, step_output& output);
std::vector<step_failure_kind> drive_steps(solver_state& state, step_limit limit, step_observer const& observer);
```

`solver/src/solve_pipeline.h`

```cpp
// solve_pipeline.h: solve-entry.ts solveSkeletonObserved
solve_outcome solve_observed(std::span<vector2 const> outline, solve_options options, step_observer const& observer);
```

`solver/src/solve_summary.h`, `solver/src/public_doubles.h` (amended by SSC.D464)

```cpp
// solve_summary.h: solve-entry.ts summarise and its push helpers
using boundary_reports = strong_value<struct boundary_reports_tag, std::vector<diagnostic>>;
using solver_reports = strong_value<struct solver_reports_tag, std::vector<diagnostic>>;
using causality_reports = strong_value<struct causality_reports_tag, std::vector<diagnostic>>;
struct solve_reports
{
    boundary_reports boundary;
    std::vector<step_failure_kind> failures;
    solver_reports solver;
    causality_reports causality;
};
std::vector<diagnostic> gather_diagnostics(solve_reports reports, graph const& solved);
bool is_complete(std::span<diagnostic const> gathered, graph const& solved);
// public_doubles.h: decision 40's last pass
void settle_public_doubles(graph& solved);
void settle_public_doubles(std::span<diagnostic> reports);
```

`solver/src/graph_denormalisation.h`

```cpp
// graph_denormalisation.h: normalisation.ts denormaliseGraph
void denormalise_graph(graph& solved, normalisation across);
```

`solver/src/causality_check.h`

```cpp
// causality_check.h: causality-check.ts checkWavefrontCausality
std::vector<diagnostic> find_causality_violations(graph const& solved, perceptual_floor_length floor,
                                                  to_unit_factor to_unit);
```

## 2. Decisions / Specification

### What is this node's

1. **This node owns every solver path that a step of one ring takes**, and the rest go elsewhere:

   | Upstream | Node |
   |---|---|
   | `solveSkeleton`, `solveSkeletonStepped`, the driver, context, wavefront and layer links, bisections, collisions, splits, event order, coincidence, whole events on one ring, the three handlers, the terminal ladder, causality, denormalising graphs and snapshots | 7 |
   | `componentsOfRings`, `closeFlatRings`, `crossRingRuns`, third fronts, the facing gap, `linkMergeGapOnWall`, both layer refusals, `wavefrontVertexAt`, `wallsAreAntiparallel`, `gapOnFasterWall`, `simultaneous_across_rings`, the holed guard | 8 |
   | `checkWavefront` (DIFF-33) | 7, as a test-side check |
   | offsets and every other reader of a finished graph | 10, 11 |

2. **Code that is written over any number of loops or rings is ported as written**, the graph, the first rings, the
   bisections, the exterior gap, the piece rule and the child order among them, so node 8 adds paths and rewrites none
   of these.
3. **What no solve reads is not ported** (LE.R16):
   - the arrival error model whole: `uncertainty`, the position budgets, `chargeSitingResidual`, the per-pair window and
     every function of `constants.ts` that only feeds them (DIFF-09), each being without side effect or failure and read
     by no decision *(inferred from every reader of those names)*;
   - the context's carried and unspent simultaneity window, and the fields `offsetDistance` and the two distances of
     `intersectionData`;
   - `checkSharedParents`, `ensureDirectionNotReversed`, `linkInitialRing`, `addNode`, `interiorEdgeIndex`, the two
     primary-bisector lookups and `loopNeighbours`, for which a search found no caller in a solve;
   - the decomposition and merge (DIFF-02), the legacy entries (DIFF-10), the loggers (DIFF-22) and the probe (DIFF-23).

### The seam with node 8

4. **Until node 8 lands, a step of several rings is refused as `multi_ring_step_refused`** *(the user's ruling,
   SSC.D186)*: the kind is pushed, the step fails as `several_rings` before it changes anything, and the result is
   incomplete with `step_failure` and `unresolved_edges`, so no unfinished holed answer reads as solved and no temporary
   kind enters the public enum. It differs from upstream only until node 8 narrows that refusal to a step holding a
   ring of fewer than three bisectors, which upstream keeps, and is no register row, as it is an unfinished part of the
   port and no release comes before node 8 (amended by SSC.D275).
5. **A holed input is otherwise an ordinary input of the solve**: node 6's refusals and diagnostics, one first ring per
   loop, and a snapshot 0 equal to upstream's bit for bit.
6. **A single-loop solve takes every step as a step of one ring** *(inferred from upstream's comments and its child
   rule; unmeasured over the traces)*, and the export proves it for every case it writes. Upstream breaks it on the
   202-vertex comb of DIFF-71, taking a step of two rings (SSC.F124), and only by its bound of 64 on the walk of cuts:
   with that bound raised to 1000 it solves the comb complete in 203 dispatched steps, each of one ring. Under
   DIFF-71's bound this library does the same, which `skeleton.single_loop_diff_71.comb` holds, as a step of two rings
   would leave the solve incomplete (amended by SSC.D330 and SSC.D503).

### The public solves

7. **Both solves are one pipeline**: the prepared boundary, the solve in unit space, the one crossing back to caller
   space, the causality check and the summary. The stepped solve only adds an observer, so its `result` is
   `solve_skeleton`'s bit for bit. Node 8's holed guard will sit on the unit-space graph after the last step and
   before the crossing back, and its findings will be pushed after `unresolved_edges` (41) (amended by SSC.D275).
8. **A refusal is node 6's, returned unchanged by both solves and with no snapshot** (DIFF-01). The floating-point
   environment check is thereby the first act of every solve (scope 29).
9. **No outline that crosses itself reaches the solver** (DIFF-02), so upstream's merged path, its `self-intersecting`
   report and its absent maps (DIFF-43) have no counterpart here.
10. **`prepared_boundary` carries the resolved perceptual floor**, so that node 6's default for it has one home.
11. **The tolerances are derived once, when the state is made**: the lane by `compute_coaxiality_floor` and the
    resolution by `compute_angular_resolution`, both of the perceptual floor. No step reads the noise floor.
12. **The state is one call's value**: no static, no observer installed process-wide and no view kept of caller data
    (scope 15, 16).

### The graph

13. **The exterior graph is built from the prepared boundary and checks nothing**, as node 6 35 makes its table and
    weights invariants: node `i` and edge `i` per vertex, edge `i` running to the next node of its own loop with
    `make_basis` of its two ends, and the weights and loop table copied (DIFF-39's refusals are unreachable).
14. **An id is an index and nothing is ever removed**: an interior edge's record is at its id less
    `num_exterior_nodes`, and `graph.edges`, `accepted` and `wavefront` grow together.
15. **An edge's rank is derived at each read and never stored**: `primary` exactly where its source's id is below
    `num_exterior_nodes`, so a bisector born at a point that merged into an exterior node is primary, as upstream's is.
16. **A node is found before it is added**: the lowest id whose position is the same point in
    `arithmetic_same_point_box`, exterior nodes included, and only otherwise a new node at exactly that position. A
    non-finite position is a failure that changes nothing.
17. **`in_edges` is kept in ascending id order and may hold an id twice**: every addition re-sorts and none removes
    duplicates, and a superseded snap leaves its in-edge, as upstream's does.
18. **Cross-wiring gives each edge the other's source as target** and adds the second edge to the first's source, then
    the first to the second's.
19. **`interior_edge.length` is `largest_finite_double` from birth to result**, upstream's sentinel, and is never
    denormalised. `culled` is set only where a closure leaves an edge's target equal to its source.

### A failed step

20. **A failure is a value that returns at once through every caller to `advance_steps`** (scope 13, 22, DIFF-26): the
    changes made before it stay, nothing after it runs for that input, its children are none, and the step goes on with
    its next input.
21. **What a failure leaves is visible to what runs later and is kept**: edges already born, acceptances, diagnostics
    already pushed, and pending-birth tokens still standing in stored links, which upstream's later readers meet.
22. **Each reachable throw of upstream's is one kind, raised at upstream's point**:

    | Upstream | Kind | Changed before it, for that input |
    |---|---|---|
    | `refuseStep` for several rings, until node 8 | `several_rings` | the refusal's diagnostic |
    | `activeExteriorEdgeSegments`, a segment whose `to` is not live, asked of all the wall's segments before the step's filter | `broken_wavefront_link` | the memo alone, or the pair's snaps |
    | `addBisectionEdge`; `generateSplitEventFromTheEdgeItself`, after the direct strike found no segment | `accepted_parent` | whatever preceded that birth; nothing of that split |
    | `findOrAddNode`, a non-finite position | `non_finite_node` | whatever preceded that termination |
    | `assertMergesAreAnchored`, either of its two | `unanchored_merge` | the memo, and a completion's diagnostic |
    | `linkPairCollapse` | `non_adjacent_collapse` | the layer's earlier events, then both colliders terminated and accepted |
    | the pair's last throw | `no_pair_event` | any snap it made |
    | the triangle's last throw | `no_triangle_event` | nothing |
    | the generic step's `Unable to generate any collisions` | `no_layer_event` | nothing |
    | `stepAlgorithm`, a child of one bisector | `one_bisector_child` | that input's whole step, and its other children still go on |
    | none (DIFF-07) | `step_limit_reached` | the steps taken |

    `bear_births` also fails with `broken_wavefront_link`, before any birth of the layer is borne, where an unborn
    partition or collapse token is unknown to the layer or either of its parents lies in no loop. No solve reaches it
    (amended by SSC.D405 and SSC.D503).

23. **A throw that no solve can reach gets no branch** (LE.R16): the three arity guards and the guard on fewer than two
    bisectors, which the driver's dispatch decides, `weightOf` of an interior edge, segments asked of an interior edge,
    and the loop lookups' three. The parameter types and node 6's table hold each. The one exception is the refusal of
    `bear_births` under 22 (amended by SSC.D405 and SSC.D503).
24. **`detail` is one fixed sentence per failure and per diagnostic, built with no stream, locale or number formatting**
    (DIFF-12, scope 20), and a step refusal's diagnostic and failure share theirs.

### The driver

25. **A solve starts from one step input of every first bisector in id order**, and the first boundary is observed with
    that input and no failure. Initialisation cannot fail, as no edge is accepted when it runs.
26. **A step handles its inputs one after another in their order over the one state**, so a later input sees an earlier
    one's changes. Children and failures are gathered in that order.
27. **An input is dispatched by its rings, then by its size**: several rings to the refusal, two bisectors to the pair,
    three to the triangle and more to the generic layer. `step_members` holds the input for exactly that call, however
    it ends.
28. **A child of no bisector is a finished region and is dropped, and a child of one is a failure**, one per such child.
29. **Exterior edges are accepted at a step boundary and nowhere else**: after every step, failed or not, each wall in
    id order is accepted if no live bisector names it as either parent. Acceptance is never withdrawn.
30. **Each step boundary is observed after that acceptance**, with the inputs still to run and that step's failures
    alone. The driver ignores what the observer does, and production's one observer takes snapshots.
31. **The step limit is `16 * num_exterior_nodes + 64`, of steps taken and of interior edges alike** (DIFF-07,
    CSAFE.R24), as a step count alone does not bound births that can triple in a step. Where inputs remain after a step
    and either count has reached the limit, `step_limit_reached` joins that step's failures and no input remains.
32. **The limit cuts no solve of the oracle's** *(inferred: its longest single-loop solve has 81 snapshots at 120
    exterior nodes, against a limit of 1,984, and no single-loop graph has over 355 edges, exterior ones included
    (measured))*, and the proof spec tests that each stays within half of it.

### Causality

33. **The check reads the finished graph in caller space and carries each length into unit space by `to_unit_scale`**
    before it meets the perceptual floor. It reads no solver state and changes nothing.
34. **An exterior node is dated zero on the wall leaving it, and an interior node by the clockwise parent of its first
    incident interior edge**, in-edges before out-edges, at its `compute_distance_to_supporting_line` from that wall. A
    node with none has no date and is skipped.
35. **The offset oracle violates on `target < source - floor * faster`**, with each side cross-multiplied by the other's
    weight and `faster` the `minimum` of the two weights. Worked: unit weights, source at 0.5, target at 0.4 and floor
    1e-6 violate with magnitude 0.1, and target 0.6 does not.
36. **The clearance oracle violates on `reached > standing + floor * faster`, in that arrangement** (DIFF-31):
    `reached` is the node's unit distance times the slowest weight, `standing` its unit clearance from the nearest wall
    segment times its dating weight, and `faster` the `minimum` of those two weights.
37. **The direction oracle skips a travel whose `compute_hypotenuse_slow`, in unit space, is at most the floor, and a
    positive dot of the unit travel with the basis**, so a NaN is a violation. Its magnitude is `-dot * length *
    to_unit`, NaN for a NaN travel: a known defect against scope 47, kept from upstream to node 12 (SSC.D10), with no
    refusal, and an issue note once the invariant rows show one (amended by SSC.D290, SSC.D314).
38. **The rate oracle violates on a rate `cross(basis, clockwise parent's basis)` below zero, unless the parents are
    antiparallel**, so a NaN rate is no violation. Antiparallel is upstream's expression written out with
    `compute_hypotenuse_slow` and never `is_sine_below`, whose root of squares differs *(amended by SSC.D314)*.
39. **The violations are ordered offset, clearance, direction, rate, and by id within each**. Clearance names a
    `node_id` and the other three an `edge_id`, and every magnitude is in unit space.

### The result

40. **Denormalising moves exactly two things, once per graph**: each position by `denormalise_position` and each
    present `max_offset` by `denormalise_length`. Bases, weights and lengths are not denormalised, and each snapshot is
    carried back on its own. After that, and after the causality check has read the result's graph, every `-0`
    among the public doubles of the result and of every snapshot is set to +0: positions, lengths, bases, offsets and
    the causality magnitudes, as 37's is `-0` when the dot is +0. This last pass over the public doubles also sets
    every `max_offset` of +infinity absent in the result and in every snapshot (DIFF-70, scope 21).
    The birth scan rejects crossings at wall endpoints. In `pentagon_house`, rays 7 and 8 exit through vertices
    4 and 1 respectively, so only a parallel non-parent wall contributes to each minimum, giving +infinity
    (events 13, 14, SSC.F119). The solve keeps upstream's +infinity. An absent bound skips the event comparison.
    A bound of +infinity leaves finite arrivals unchanged but can mark a non-finite arrival `out_of_bounds`
    without changing its time (events 28) (amended by SSC.D258, SSC.D263, SSC.D300).
41. **Diagnostics have upstream's order** (DIFF-44): the boundary's, every step failure in order, the solve's own
    reports in order, the causality violations, then one `unresolved_edges` if any interior edge has no target. So
    `single_offset_cross_junction` reads `step_failure`, `coaxial_completion`, `unresolved_edges` *(measured)*.
42. **`complete` is true exactly when no diagnostic `is_blocking` and an interior edge exists**. A causality violation
    does not block it, and acceptance is not read.
43. **There is one snapshot per step boundary, the first after initialisation**, and the last is the result's graph bit
    for bit. `first_failed_snapshot` is the first boundary whose own step recorded a failure, and is absent if none did.

### Numbers, order and style

44. **Every operation, its order and its comparison are upstream's** (CSAFE.R16, node 5 5, 6, 10):
    `compute_hypotenuse_slow` only where upstream writes `Math.hypot` *(amended by SSC.D314)*, the root of squares where
    it writes that, a product left to right, a written comparison never negated and a number as a condition through
    `is_truthy`.
45. **Every sort is `sort_stably` with upstream's `compare(a, b) < 0` as the predicate** (scope 31, DIFF-67), and where
    upstream takes the first of a sorted list it is sorted and not scanned for a minimum, as the two differ under an
    inconsistent comparator.
46. **No order that can reach a result comes from a container's own** (scope 32, DIFF-53): candidates, pending births
    and their settling run in insertion order, and a map is only looked up.
47. **No standard algorithm receives a predicate that computes on a double** (foundation 9): those scans are loops or
    `sort_stably`, in guarded sources.
48. **No strong value of a double is compared as such**: code compares `.value`, as `strong_value` withholds equality
    there (SSC.D177), and no public struct gains an operator.
49. **Each new source whose own code performs floating-point arithmetic carries its fusion probe, joined to
    `is_fp_environment_supported`** (SSC.D175), and enters the solver's list, the unity smoke and
    node 5's unity probe. A source that only compares, or only calls node 5, carries no probe and still enters those
    three lists (amended by SSC.D231).
50. **The C++ follows cpp-style and cpp-safety**: open structs and free functions, no raw pointer, at most four
    parameters, ids re-resolved after any growth (CSAFE.R1), every loop bounded by what it walks, and none recursive.
51. **The pun check covers every struct of the three specs' §1 and every parameter list but four** (scope 68, CPS.R70):
    `compare_arrivals`, `get_later_arrival`, `do_arrivals_share_moment` and `compare_edge_ids` each take two operands of
    one operation, which share a type as node 5 4 has it. No exemption is added for any other list.
52. **The version stays `0.1.0-dev` and the changelog records an API addition with no output change**, as nothing
    solved before it.

### What this spec rests on

53. **This node changes one declaration of another node's**, `prepared_boundary`'s added field, amending node 6's roster
    in the change that adds it, and needs no primitive beyond node 5's: `determinant3`, the distance along a ray and
    every comparator are this node's (node 5 1).
54. **A change to what this spec is written against moves it as follows**:

    | Change | Moves |
    |---|---|
    | `graph`, `diagnostic` or a result type (node 4) | this roster, the result decisions and the proof's comparison |
    | `prepared_boundary` or `prepare_boundary` (node 6) | `make_solver_state`, the graph and pipeline decisions |
    | `solve_options` (node 6) | the two public declarations and `solve_observed` |
    | `is_blocking` or the conversions (node 6) | `complete` and denormalising, by name alone |
    | `intersection_kind`, `ray_intersection`, `ray` or a role type (node 5) | the events spec's roster |
    | `sort_stably`'s contract (node 5) | the order decisions here and in the events spec |
    | node 6's renames from review (`count_skeleton_holes`, made at `e001d25`; the reader's `boundary`, still open) | nothing; the tests' spelling of the latter |
    | scope §1's signatures | the changelog and both public headers; no internal decision |

55. **The loop helpers stay private** *(interpretation of DIFF-36 and scope §1, for the lead)*: no capability names
    them and node 10 can include the private header inside `solver/`, although upstream's barrel exports the finder and
    the adjacent edge. `loopNeighbours` is in no barrel, and its one caller is a debug helper.

## 3. Deferred (explicitly out of scope)

- Every path of a step of several rings, and the holed guard: node 8.
- Cures of the defects this node reproduces: after parity, corrections apart (scope 25, SSC.D602).
- The shared-source pair's culling (DIFF-15): as upstream until parity.
- A public observer (DIFF-23) and a logging hook (DIFF-22): candidates for after parity.
- The four debug helpers (DIFF-21): no capability or node names them, and the register holds whether to keep them.
- A faster algorithm, and any cache beyond upstream's: node 14 measures the cost first.

## 4. Retirement

- `several_rings`'s refusal of every step of several rings, narrowed by node 8 to a step holding a ring of fewer than
  three bisectors, as upstream keeps it; the kind keeps its name (SSC.D328; amended by SSC.D275).
