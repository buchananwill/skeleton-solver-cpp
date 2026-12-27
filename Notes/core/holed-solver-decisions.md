---
title: "Holed Solver: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-19
part_of: [standalone-solver-roadmap.md]
depends_on: [single-loop-decisions.md]
verified_by: [skeleton.solve_stages, skeleton.holed]
---

# Holed Solver

This spec traverses node 8, Holed solver, of the [roadmap](./standalone-solver-roadmap.md): join and divide,
simultaneous rings, flat rings, the third front and the holed guard, so that a step of several rings, which node 7
refuses as `multi_ring_step_refused`, is solved as upstream solves it. Its component spec,
[holed proof](./holed-solver-proof-decisions.md) ("proof n"), fixes the data, tests, known reds and parity that make the
exit measurable, "the holed roster and sweep match, and every named refusal has a green test". It fixes declarations
(§1) and behaviour (§2), without function bodies. [Single-loop](./single-loop-decisions.md) is "node 7 n",
[single-loop events](./single-loop-events-decisions.md) "events n", [single-loop proof](./single-loop-proof-decisions.md)
"node 7 proof n", [boundary](./boundary-decisions.md) "node 6 n" and the
[retirement spec](./reference-retirement-decisions.md) "retirement n". Events 54 to 71 stand in the
[layer spec](./single-loop-layer-decisions.md) and 72 to 82 in the [terminal spec](./single-loop-terminal-decisions.md),
under those numbers. `DIFF-nn` is a row of the [register](./difference-register.md) or of the retirement spec.

Upstream was read at `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, and the pin is now `6ae0121` (SSC.D527), which differs from it only in `solver-context.ts`'s `isReflexEdge` and tests, under `packages/core/src/straight-skeleton`. No
program was run. *(measured)* is a tally read from the committed oracle by text search on 2026-12-19,
*(interpretation)* this writer's reading of an approved text or of the TypeScript, *(inferred)* a reading not run, and
*(unmeasured)* what was not tried.

**Two stages.** §2's decisions are stage one: they rest on the TypeScript and node 7's approved specs and are fixed
here. §1 is stage two, **read against node 7's merged code at `ee5865a`**, so each declaration that touches that code
says where it stands. Where node 7's specs or its plan would have had to change for node 8 to add paths and rewrite none
(node 7 2), the lead's [seam report](./node8-seam-report.md) asked the question; §5 records the ones the user has ruled.

## 1. Type Roster

```text
solver/src/   new: layer_refusals, ring_components, flat_rings, ring_children, holed_guard: each {h,cpp};
              cross_ring_runs.cpp and third_fronts.cpp, beside the type-only headers node 7 merged
              amended: step_failure.{h,cpp}, wall_time.{h,cpp}, cross_ring_runs.h, third_fronts.h,
              whole_events.{h,cpp}, layer_links.{h,cpp}, solve_summary.{h,cpp}; the bodies of dispatch_step
              (step_driver.cpp), handle_layer and climb_ladder_for_layer (layer.cpp), resolve_layer_events
              (layer_resolution.cpp) and solve_prepared (solve_pipeline.cpp)
solver/CHANGELOG.md   one line under `### Output changes`
```

All in `skeleton_solver::detail`. `[[nodiscard]]` is on every function that returns a value and is omitted here. Types
not declared here are node 5's, node 6's or node 7's §1.

`solver/src/step_failure.h` (merged; enumerators appended, and the table of SSC.D323 in `step_failure.cpp`, which holds
the refusal column, gains their rows)

```cpp
enum class step_failure_kind
{
    several_rings, broken_wavefront_link, accepted_parent, non_finite_node, unanchored_merge, non_adjacent_collapse,
    no_pair_event, no_triangle_event, no_layer_event, one_bisector_child, step_limit_reached,
    // node 8; refused as multi_ring_step_refused
    no_event_across_rings, ring_crosses_itself, ring_without_area, witness_beside_outer_ring, witness_in_no_outer_ring,
    flat_segment_against_wall, flat_segment_off_front, flat_stretch_cover_count, flat_stretch_same_way,
    flat_stretch_walls_not_antiparallel, flat_stretches_meet, flat_not_a_tree, flat_not_one_line,
    flat_stretch_under_bar, flat_level_not_newborn, flat_level_off_stretch, flat_level_doubled,
    // node 8; refused as simultaneous_across_rings
    third_front_refused, merge_across_rings_unpaired, merges_share_across_rings, split_meets_third_front,
    // node 8; no refusal, so no diagnostic (decision 9)
    no_final_event,
    count, // SSC.D323's last member, which is no failure; every kind stands before it
};
// step_failure.cpp's constexpr array of {kind, description, refusal} rows, merged, grows from 11 rows to 33. Its
// static_asserts hold that the array's size is count, that row i holds kind i and that every description is present
// and distinct. describe_step_failure and find_refusal_diagnostic are its bounds-checked indexes, and the driver's
// add_step_failure pushes a refusal's diagnostic from the second (seam S9). Merged and unchanged:
std::optional<diagnostic_kind> find_refusal_diagnostic(step_failure_kind kind);
```

`solver/src/graph_edits.h` (merged and unchanged)

```cpp
step_result<node_id> find_or_add_node(graph& solved, vector2 position); // findOrAddNode
```

`solver/src/wall_time.h` (merged; this is added)

```cpp
bool are_walls_antiparallel(solver_state const& state, clockwise_parent_id clockwise,
                            widdershins_parent_id widdershins); // wallsAreAntiparallel
```

`solver/src/merge_types.h` (merged and unchanged; `merge_gap` stands here too)

```cpp
using merge_run = strong_value<struct merge_run_tag, std::vector<edge_id>>; // contiguous, in its ring's clockwise order
```

`solver/src/vertex_event.h` (merged and unchanged, seam S3)

```cpp
std::vector<merge_run> find_contiguous_runs(wavefront_ring const& ring, std::span<edge_id const> members);
std::vector<merge_gap> make_merge_gaps(graph const& solved, std::span<merge_run const> runs);    // mergeGaps
std::vector<birth_token> bear_gaps(solver_state& state, layer_links& layer, std::span<merge_gap const> gaps,
                                   node_id source);                                             // bearGaps
```

`solver/src/cross_ring_runs.h` (its two aliases merged; the function is added)

```cpp
using cross_ring_runs = std::array<merge_run, 2>; // the run on the ring that comes first in the step's rings, then the other
using merge_placement = std::variant<wavefront_ring, cross_ring_runs>;            // MergePlacement
std::optional<cross_ring_runs> find_cross_ring_runs(std::span<wavefront_ring const> rings,
                                                    std::span<edge_id const> merge_edges); // crossRingRuns
```

`solver/src/third_fronts.h` (`facing_gap`, `third_front_cut` and `third_front` merged; the rest is added)

```cpp
using facing_gap = strong_value<struct facing_gap_tag, int>;     // an index into the merge's gaps
struct third_front_cut { std::vector<merge_gap> gaps; facing_gap facing; wavefront_segment segment; };
struct third_front { std::vector<collision_event> splits; std::optional<third_front_cut> cut; }; // no cut: refused
struct wall_meeting { merge_position position; node_id source; };
bool meets_third_front(collision_event const& split, coincident_merge const& merge);              // meetsThirdFront
std::optional<facing_gap> find_facing_gap(solver_state const& state, std::span<merge_gap const> gaps,
                                          exterior_id wall);                                      // wallFacingGap
std::optional<third_front> find_third_front(solver_state const& state, coincident_merge const& merge,
                                            merge_placement const& placement,
                                            std::span<collision_event const> events);            // thirdFrontOf
std::vector<birth_token> bear_merge_on_wall(solver_state& state, layer_links& layer, third_front_cut const& cut,
                                            wall_meeting at);                                     // bisectionsForMergeOnWall
```

`solver/src/whole_events.h` (merged, and amended as these say)

```cpp
struct whole_merge
{
    coincident_merge merge;
    merge_placement placement;
    std::optional<third_front> meeting; // set only on a step of several rings
};
struct merge_termination { merge_arrivals arrivals; node_id node; };
// find_whole_events keeps events §1's signature and gains the cross-ring placement.
void attach_third_fronts(solver_state const& state, std::span<whole_merge> merges,
                         std::span<collision_event const> events);                               // withThirdFronts
// resolve_whole_merge calls this (seam S2), and it retires the arrivals once after bearing (SSC.D393).
// was: step_result<std::vector<birth_token>>, whose one failure is the cross placement's stand-in, which goes.
std::vector<birth_token> bear_whole_merge(solver_state& state, layer_links& layer, whole_merge const& whole,
                                          merge_termination const& at);                           // bisectionsOfWholeMerge
```

`solver/src/layer_refusals.h`

```cpp
std::optional<step_failure_kind> find_whole_layer_refusal(std::span<whole_merge const> merges);
std::optional<step_failure_kind> find_pairwise_layer_refusal(solver_state const& state,
    std::span<wavefront_ring const> rings, std::span<collision_event const> events); // may also be unanchored_merge
```

`solver/src/layer_links.h` (merged; these are added)

```cpp
struct wall_cut { merge_gap gap; wavefront_segment segment; vector2 position; }; // the facing gap, and where its wall is cut
// layer_links.cpp's find_struck_piece takes the striker's ring from its caller (seam S19).
std::array<birth_token, 2> link_merge_gap_on_wall(solver_state& state, layer_links& layer, wall_cut const& cut,
                                                  std::array<bisection, 2> born);                // linkMergeGapOnWall
```

`solver/src/ring_components.h`

```cpp
using layer_time = strong_value<struct layer_time_tag, double>;
using newborn_ids = strong_value<struct newborn_ids_tag, std::vector<edge_id>>; // born in this layer
struct layer_reading { layer_time time; newborn_ids newborn; };
struct measured_ring { std::vector<vector2> polygon; double area; bool is_degenerate; };            // RingArea (SSC.D562)
struct ring_component { wavefront_ring outer; std::vector<wavefront_ring> inner; };                 // RingComponent
// Reads split_validation.h's make_vertex_at_offset (seam S17).
vector2 find_wavefront_vertex(solver_state const& state, edge_id bisector, layer_time time);       // wavefrontVertexAt
std::vector<vector2> find_ring_polygon(solver_state const& state, wavefront_ring const& ring,
                                       layer_reading const& at);                                    // ringPolygonAt
measured_ring measure_ring_area(solver_state const& state, wavefront_ring const& ring, layer_reading const& at);
step_result<std::vector<ring_component>> find_ring_components(solver_state const& state,
    std::span<wavefront_ring const> rings, layer_reading const& at);                               // componentsOfRings
```

`solver/src/flat_rings.h`

```cpp
using plan_node = strong_value<struct plan_node_tag, int>; // an index into a plan's nodes
struct flat_stretch // FlatStretch; written with designated initialisers (SSC.D327)
{
    plan_node from;
    plan_node to;
    clockwise_parent_id clockwise_wall;     // the front running from `from` to `to`
    widdershins_parent_id widdershins_wall; // the front running back
};
struct level_end { edge_id member; plan_node end; };
using ridge_stretches = strong_value<struct ridge_stretches_tag, std::vector<flat_stretch>>; // not stretches' type
struct flat_ring_plan // FlatRingPlan
{
    wavefront_ring ring;
    std::vector<vector2> nodes;           // each node's seed
    std::vector<plan_node> node_of;       // by ring index
    std::vector<flat_stretch> stretches;
    std::vector<level_end> level_ends;    // levelEnd, in insertion order
    ridge_stretches ridges;               // the stretches no level member runs along
};
step_result<flat_ring_plan> find_flat_ring_plan(solver_state const& state, wavefront_ring const& ring,
                                                layer_reading const& at, std::span<vector2 const> polygon);
step_result<std::vector<edge_id>> close_flat_rings(solver_state& state, std::span<wavefront_ring const> rings,
                                                   layer_reading const& at); // the ids closed
```

`solver/src/ring_children.h`

```cpp
layer_time find_layer_time(std::span<collision_event const> events);
// Calls layer_children.h's order_child_steps, over child_group groups and an explicit outgoing list (seam S7).
step_result<std::vector<step_input>> close_rings_into_children(solver_state& state, step_input const& input,
    std::span<collision_event const> events, layer_births const& births);                       // childrenOfSeveralRings
```

`solver/src/holed_guard.h`

```cpp
struct wall_reading { double distance; edge_weight weight; };                                     // WallReading
using later_wall_reading = strong_value<struct later_wall_reading_tag, wall_reading>;
using earlier_wall_reading = strong_value<struct earlier_wall_reading_tag, wall_reading>;
double measure_gap_on_faster_wall(later_wall_reading later, earlier_wall_reading earlier);         // gapOnFasterWall
std::vector<diagnostic> find_holed_violations(graph const& solved, perceptual_floor_length floor); // unit space
```

## 2. Decisions / Specification

### What is this node's

1. **Node 8 ports these upstream sites, and node 7 ports none of them** (node 7 1):

   | Upstream file | Function or site | Node 8 |
   |---|---|---|
   | `step-driver.ts` | `handleAlgorithmStepInput`, its several-ring branch | narrows node 7's refusal to a ring under three, else the layer |
   | `algorithm-complex-cases.ts` | `terminalLadderLayer`'s ring check; `resolveLayerEvents`' third fronts; `refuseUnsettledLayer`; `resolveWholeMerge`'s third-front reading; `childrenOfSeveralRings`, `componentsAsChildren` | the several-ring phases of `handle_layer` |
   | `whole-events.ts` | `asWholeEvents`' cross-ring path, `withThirdFronts`, `thirdFrontOf`, `runsOf`, `meetsThirdFront`, `wholeLayerRefusal`, `pairwiseLayerRefusal`, `bisectionsOfWholeMerge`'s on-wall and cross alternatives | `whole_events`, `third_fronts`, `layer_refusals` |
   | `vertex-event.ts` | `crossRingRuns`, `gapDirection`, `wallFacingGap`, `bisectionsForMergeOnWall` | `cross_ring_runs`, `third_fronts` |
   | `layer-links.ts` | `linkMergeGapOnWall` | `layer_links` |
   | `flat-rings.ts` | the whole file | `flat_rings` |
   | `ring-components.ts` | the whole file | `ring_components` |
   | `solver-context.ts` | `wavefrontVertexAt` | `ring_components` |
   | `wall-time.ts` | `wallsAreAntiparallel`, `gapOnFasterWall` | `wall_time`, `holed_guard` |
   | `holed-guard.ts` | the whole file | `holed_guard` |
   | `solve-entry.ts` | `verifySolvedGraph`'s holed branch, `summarise`'s guard push | the pipeline |

2. **These sites stay unported, as no solve of any loop count reaches them with an effect** (node 7 3, LE.R16):
   `checkSharedParents`, `linkInitialRing`, the two primary-bisector lookups and `loopNeighbours` have no caller in a
   solve, holed or not *(inferred from a search of every caller)*; `chargeSitingResidual` is called by both whole
   resolution and split siting but writes only the position budgets that DIFF-09 leaves out; and the probe's
   `flatRingClosed` and `thirdFrontResolved` are DIFF-23's.
3. **Every node 7 decision binds a step of several rings unchanged** except where a decision below adds a path, and
   node 7 2's code over any number of rings (the first rings, the piece rule, the exterior gap of two loops, the child
   order) is reused as ported.

### The driver

4. **A step of several rings goes to the layer, never to the pair or the triangle, unless a ring of it holds fewer
   than three bisectors**, when the step is refused as `several_rings` before it changes anything. The kind keeps node
   7's name and diagnostic, and only its condition narrows.
5. **The driver's rings and the layer's are one reading**: nothing changes the links between the two, so `handle_layer`
   takes the rings the driver found.

### Refusals

6. **A refusal is a failure kind whose diagnostic is pushed first**, with the diagnostic column of the step failure
   table (SSC.D323), read by `find_refusal_diagnostic`, naming `multi_ring_step_refused` for `several_rings` and the
   seventeen node 8 kinds from `no_event_across_rings` to `flat_level_doubled`, and `simultaneous_across_rings` for the
   four from `third_front_refused` to `split_meets_third_front`. Upstream pushes then throws, and no code runs between
   the throw and the catch, so the diagnostic pushed wherever node 7 pushes its one refusal's lands at the same place in
   the result *(interpretation)*.
7. **Each refusal kind is raised at upstream's point, with nothing changed after it, and leaves what came before**
   (node 7 20, 21):

   | Upstream site | Kinds | Changed before it, for that input |
   |---|---|---|
   | `handleAlgorithmStepInput` | `several_rings` | nothing |
   | `terminalLadderLayer`, a step of several rings with no event | `no_event_across_rings` | the memo |
   | `refuseUnsettledLayer` over `wholeLayerRefusal` | `third_front_refused` | the memo |
   | `refuseUnsettledLayer` over `pairwiseLayerRefusal` | `merge_across_rings_unpaired`, `merges_share_across_rings`, `split_meets_third_front` | the memo |
   | `closeFlatRings` | the twelve `flat_` kinds, by the clause the first failing candidate fails | the layer resolved, its births borne and settled; no ring closed |
   | `componentsOfRings` | `ring_crosses_itself`, `ring_without_area`, `witness_beside_outer_ring`, `witness_in_no_outer_ring` | that, and every flat ring closed |

8. **A refusal's detail is one fixed sentence per kind** (node 7 24, DIFF-12), the description in its row of the step
   failure table (SSC.D323), so the flat-ring clause is named by its kind's sentence and no number is formatted.
9. **Node 7's other kinds are raised on node 8's paths exactly where upstream throws**: `accepted_parent` from a flat
   ridge's birth, `non_finite_node` from a flat ring's node, and `unanchored_merge` from the pairwise refusal's
   clustering. A layer of several rings whose final event set is empty fails as `no_final_event`, the one kind node 8
   adds with no diagnostic, at upstream's `childrenOfSeveralRings`, where `reduce` throws on the empty set: the layer
   resolved and its births borne and settled, no ring closed (SSC.D569). `find_layer_time` takes a non-empty set.

### The layer of several rings

10. **A step of several rings with no event never climbs the terminal ladder**: it is refused as
    `no_event_across_rings` before the first rung is asked.
11. **On a step of several rings a merge on no one ring is placed across rings where it is one run on each of exactly
    two rings**, and otherwise makes the layer not whole, so that it narrows and, failing that, goes pairwise. A merge
    on one ring keeps the ring placement, the first ring in order holding every member.
12. **Runs across rings are found as upstream's `crossRingRuns`**: the touched rings in ring order must be exactly two
    and hold every member once between them, and each must hold one contiguous run that is not its whole ring, the run
    on the first touched ring first.
13. **Third fronts are attached only on a step of several rings, after the final event set and its resolution are
    fixed, and before anything is resolved**, from runs, walls and weights alone. A merge's third front is every event
    that meets it, sorted by `compare_edge_ids`: a split whose instigator is a member and neither end of whose struck
    segment is.
14. **A third front is refused, in this order, where its splits strike more than one wall, where a ring placement is
    one run that is its whole ring, where a gap taken in order has no direction or grazes, or where not exactly one gap
    faces**. Its runs are read over every member of the merge, accepted or not, and its segment is its first split's.
15. **A gap's direction is the clockwise wall's basis where its walls are antiparallel; where their bases are the same
    direction at the angular resolution it is `rotate_clockwise_90` of the clockwise basis scaled by the clockwise
    weight if the two weights are equal and none otherwise; else it is Cramer's solution as written**:
    `x = (w_cw * n2.y - w_ws * n1.y) / det`, `y = (n1.x * w_ws - n2.x * w_cw) / det`, with `n` each wall's
    `rotate_clockwise_90` and `det = cross(n1, n2)`.
16. **A gap faces the struck wall where `dot(v, n) / (size_of_vector(v) * size_of_vector(n))` is below minus the
    angular resolution, grazes where it is at most plus it, and is clear otherwise**, `n` being the wall's
    `rotate_clockwise_90`, so a NaN cosine is clear. The first grazing gap refuses at once. Worked, on E′ of proof 2 at
    (10.5, 1.5), whose bottom wall runs (-1, 0) with `n = (0, 1)`: the gap `{cw: hole 2's bottom, ws: hole 1's bottom}`
    lies between same-facing walls of weight 1, so `v = (0, -1)`, cosine -1, and faces; the gap `{cw: hole 1's right
    wall, ws: hole 2's left wall}` lies between antiparallel walls, so `v = (0, 1)`, cosine +1, and is clear.
17. **The layer refuses once its event set is final and before its first event is resolved**: a layer resolved whole
    by its first merge, in order, whose third front has no cut; a pairwise layer by its first merge of several rings
    that has no cross-ring runs, then, where two merges share an edge, by its first interior event whose two edges lie
    on different rings, then by its first event that is a split meeting the third front of the first merge holding its
    instigator. In both ring tests every bisector on no ring counts as on one and the same ring, as upstream's absent
    map entries compare equal.
18. **A merge resolved whole bears, in this order of precedence**: the on-wall cut where its third front has one, the
    gaps of its two runs where it is placed across rings, and node 7's ring bearing otherwise. Its arrivals, terminated
    and accepted first, are its unaccepted members, and it bears nothing where fewer than two arrive.
19. **The on-wall bearing bears every clear gap first, in gap order, then cuts the struck segment at the merge's own
    position**, never the node's: `{cw: facing gap's clockwise wall, ws: struck wall}` stands between the struck
    piece's `from` and the last arrival's clockwise neighbour, and `{cw: struck wall, ws: facing gap's widdershins
    wall}` between the first departure's widdershins neighbour and the piece's end, each arrival recording its successor
    and the cut recorded as a split's is.
20. **The struck piece of an on-wall cut is chosen by node 7's piece rule with the striker's ring being the union of
    the rings through the last arrival and the first departure.**
21. **A cross-ring merge bears one gap per run, from the runs read at the layer's start**: `{cw: cp(last of R1), ws:
    wp(first of R2)}` then `{cw: cp(last of R2), ws: wp(first of R1)}`, both partitions.

### Children of a step of several rings

22. **The layer's time is the time of its final event set's earliest arrival**, by `compare_arrivals` at window zero
    and strictly earlier, the first kept on a tie (SSC.D251).
23. **The rings left are the rings among the outgoing bisectors, read once before any flat ring closes**; the flat
    rings close; the other rings go to components; the children are node 7's child order (events 71) over the
    components, each one group of its outer ring's and inner rings' members listed in outgoing order, with the closed
    ids left out of the outgoing list.
24. **A ring's polygon places a bisector born in the layer at its source node and any other at its wavefront vertex**:
    from its source along its basis by `project_from_perpendicular` of its basis, its clockwise parent's basis and the
    distance `(layer time - its birth time) * that parent's weight`, which leaves a bisector of antiparallel parents at
    its source *(interpretation of upstream's comment)*.
25. **A ring is degenerate where `!(abs(area) > compute_degenerate_area_bar(floor, perimeter))`, so a NaN area is
    degenerate**, and node 6's `is_degenerate_ring`, whose `<` differs at the bar and on NaN, is not reused (LE.R7).

### Flat rings

26. **The candidates are the rings left of three members or more that are degenerate; every candidate is tested
    before any is closed, and the first that fails refuses the step with no ring closed.** Each closed ring leaves no
    child, and closing writes no link but its own members'.
27. **A ring's members cluster into nodes in ring order, each joining the first seed with
    `size_of_vector(seed - position) <= floor` or seeding one.** A ring of one node has no segment and no stretch.
28. **The test's clauses run in §1's order, each over every item before the next clause**, with upstream's written
    comparisons: a front is off by `abs(inward distance - weight * time) > floor`, so NaN passes; a stretch is short on
    `!(length > flat_stretch_bar_floors * floor)`, so NaN is short; lengths are `size_of_vector`, never
    a hypotenuse; a piece is cut at a node within the floor of its line and more than the floor from both ends;
    and pairs of nodes are kept in first-seen order.
29. **A level member is one whose parents are antiparallel, and every level member must be newborn**; on a ring of
    more than one node each runs along the first stretch at its node whose walls are its parents, its clockwise parent
    being the wall of the way away from its node, to that stretch's far end, and at most one runs each way.
30. **Closing a flat ring puts each node at the source of its first newborn member in ring order, or else finds or adds
    a node at its seed; ends each member at its level end or its own node, culling one that ends at its source; bears
    each ridge from its `from` node to its `to` node; and accepts the members then the ridges, then retires the
    members.**

### Components

31. **A ring of exactly two bisectors is a component of its own and is never classified.**
32. **Every other ring is refused where its polygon crosses itself by node 6's `find_first_crossing` at the floor, then
    where it is degenerate**, ring by ring in order, and is outer where its signed area is below zero and inner
    otherwise.
33. **An inner ring's witness is the source position of its first member's clockwise parent**; it is refused where its
    `compute_distance_to_segment` from an edge of an outer polygon is below the floor, at the first outer in order so
    placed, and joins the outer of least `abs(area)` that contains it, the first on a tie, or is refused as in none.
34. **Components follow their outer rings' and corridors' order in the rings, each inner ring in the rings' order.**

### The holed guard

35. **The guard runs on a result of more than one loop, on the unit-space graph after the last step and before it is
    denormalised, at the solve's floor**, and reads nothing else. Upstream's factor there is exactly 1, and a product by
    1 changes no bit, so none is taken.
36. **Its findings are pushed after `unresolved_edges`, only where no diagnostic yet blocks and an interior edge
    exists**, and `complete` is read after them (node 7 41, 42). The guard changes nothing in the graph.
37. **An arc is a node pair joined by a non-culled interior edge with a target other than its source, kept in
    first-seen order with its set of wall pairs**; upstream's lowest edge id names an arc only in a detail, so none is
    kept (SSC.D560). A non-culled self-loop is one informational `holed_unculled_self_loop` each, in interior-edge
    order.
38. **The findings are ordered: self-loops, components other than one, a cycle rank other than the hole count, each arc
    with more than one wall pair, equal time by node, time order by edge, then planarity by pair.**
39. **A gap on the faster wall is `(later.distance * earlier.weight - earlier.distance * later.weight) /
    minimum(later.weight, earlier.weight)`, positive where `later` is the later.** Worked: later (3, 1) against earlier
    (1, 2), times 3 and 0.5, gives `(6 - 1) / 1 = 5`; exchanged it gives -5.
40. **Equal time takes each interior node in ascending id with the walls that are parents of its non-culled incident
    edges (a source with no target still counting, DIFF-32), and reports the node, with no number, where some ordered
    pair's gap exceeds the floor** (SSC.D560). Time order reads each node at its least wall, an exterior node or
    one with no wall at `(0, 1)`, and reports an edge whose gap from source to target exceeds the floor.
41. **Planarity compares every pair of arcs longer than the floor by `compute_hypotenuse_slow`**, each side's signed
    distance from the other's line being `(p.x - from.x) * uy - (p.y - from.y) * ux`; a pair crosses where each arc's
    two distances both exceed the floor in magnitude and differ in sign.

### Numbers, order and style

42. **Node 7 44 to 51 bind every node 8 source**: upstream's operations and order, `sort_stably` with `compare(a, b)
    < 0`, insertion order for every keyed collection (stretch pairs, arcs, level ends), no predicate computing on a
    double in a standard algorithm, a fusion probe in each source that computes, at most four parameters, and the pun
    check over every struct and parameter list of §1. `flat_stretch`'s `from` and `to` stay adjacent under CPS.R70's
    directed-edge exception, and every `flat_stretch` is written with designated initialisers; no exception covers
    `stretches` and `ridges`, so their types differ (SSC.D327).
43. **`are_walls_antiparallel` is `are_directions_same` of one basis and the other negated at the angular resolution,
    and is never merged with causality's antiparallel test**, whose root-of-squares form differs (node 7 38).
44. **No public double of a holed result or snapshot is NaN, infinite or `-0`** (SSC.D258, SSC.D263): DIFF-70's last
    step covers it, and the guard adds no double to a diagnostic.
45. **Determinism rests on ids and insertion order alone**: no order of node 8's comes from an address or a hash, and
    the union of arcs counts components and cycle rank, which no union order changes.
46. **The failure boundary for extreme holed inputs is upstream's, signalled and never refused anew**: translated holed
    cells at 1e11 to 1e13 complete with causality violations, and jittered ones are refused by name or blocked by the
    guard *(measured; proof 3)*. The step limit cuts none: no holed case records more than 12 snapshots *(measured)*.
47. **Cost is upstream's**: the guard's planarity is quadratic in arcs and the crossing test quadratic per ring of a
    several-ring layer; no cache is added, and node 14 measures.

### The result

48. **The public API is unchanged, and the changelog records one output change**: a holed input whose first step of
    several rings node 7 refused is now solved as upstream solves it, citing this spec's approval; the version stays
    `0.1.0-dev`.

## 3. Deferred (explicitly out of scope)

- A three-run vertex event solved rather than refused: after parity, under its note.
- Cures of the holed defects reproduced here: after parity, corrections apart (scope 25, SSC.D602).
- The probe's flat-ring and third-front firings as public observation: DIFF-23.
- Recursion through holes: a candidate after parity (scope).

## 4. Retirement

- Node 7's refusal of every step of several rings, narrowed to node 7 4's ring under three.

## 5. Settled questions

None is open. The user approved all four as recommended (SSC.D328). Question 4 is ruled in full by SSC.D327: `from` and
`to` are written with designated initialisers, and `ridges` has a type distinct from `stretches`.

| # | Question | Recommendation | Alternative |
|---|---|---|---|
| 1 | Are the refusals twenty-one appended failure kinds, one per site and reason with the flat ring's twelve clauses as twelve, so that CAP-11's clauses reach the detail through node 7's kind-only detail (24)? | Yes: it appends and rewrites nothing, and FlatRingClause is upstream's one closed vocabulary of reasons. | One `flat_ring_refused` kind and a clause carried beside it, which changes `step_result`'s failure type. |
| 2 | Does the driver push a refusal's diagnostic from `find_refusal_diagnostic` (seam S9)? | Yes: one place, and decision 6's equivalence holds. | A `refuse_step` helper called at each site. |
| 3 | Does `several_rings` keep its name though node 8 narrows it to a ring under three? | Yes: node 7's tests and detail keep their spelling, and the condition is upstream's. | Rename it, which rewrites unit 1 and unit 19. |
| 4 | Do `flat_stretch`'s `from` and `to` share `plan_node` under CPS.R70's directed-edge exception? | Yes: a stretch is a directed edge between plan nodes. | Two role types, compared through `.value` at every stretch lookup. |
