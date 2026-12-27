---
title: "Offsets and Faces: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-27
part_of: [standalone-solver-roadmap.md]
---

# Offsets and Faces

This spec traverses node 10, Offsets and faces, of the [roadmap](./standalone-solver-roadmap.md), under the
[scope spec](./standalone-solver-scope-decisions.md) ("scope n"). It builds Geometry's first layer over a solve's
result: the time of every node, the offset wavefront at a time with its rings, unclosed chains and degenerate cycles,
the strips of a region with their grouping and merging, and three measures. Upstream's corner correction is not this
node's: it moves to Parcels, node 15, whose own design decides corner handling, if any (SSC.D645). Its names are
geometric, of walls, faces, strips, runs, groups and depths, and none couples the problem to streets; decision 1 keeps
upstream's names beside the ones that differ (SSC.D682). Its component spec,
[geometry proof](./offsets-faces-proof-decisions.md) ("geometry proof n"), fixes the oracle data and tests that make the
exit measurable: "the layer's invariants hold over the corpus, and its values match upstream bit for bit, as recursion
needs". Each fixes declarations (§1) and behaviour (§2), without function bodies.
[Numeric foundation](./numeric-foundation-decisions.md) is "node 5 n", [boundary](./boundary-decisions.md) "node 6 n",
[single-loop](./single-loop-decisions.md) "node 7 n", its [proof](./single-loop-proof-decisions.md) "node 7 proof n",
the [oracle](./oracle-decisions.md) "oracle n", [foundation](./foundation-decisions.md) "foundation n", and `DIFF-nn` a
row of the [register](./difference-register.md) or the [retirement spec](./reference-retirement-decisions.md).

Upstream is read at `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, in `packages/core/src/straight-skeleton`:
`offset-projection.ts`, `strip-decomposition.ts`, `wall-time.ts` and `graph-helpers.ts`. The C++ is read at `c650acc`.
*(interpretation)* marks this writer's reading of an approved text or of the TypeScript, *(inferred)* a reading not
run, and *(unmeasured)* what was not tried. Nothing was run. §5 records the questions, ruled by SSC.D267.

## 1. Type Roster

```text
solver/include/skeleton_solver/   geometry_error.h, offset_projection.h, strip.h, strip_options.h: types alone;
                                  node_offsets.h, offset_wavefront.h, strip_decomposition.h, geometry_measures.h:
                                  the functions, each with its own .cpp
solver/src/                       direction_angle, geometry_environment, geometry_checks, geometry_error_text,
                                  node_times, skeleton_faces, face_clipping, tile_union, wall_runs: each {h,cpp};
                                  index_checks, vector_finiteness: each {h,cpp}, in core;
                                  geometry_fusion_probe.h; unsupported_environment_sentence.h, shared with core;
                                  tolerance_constants.h gains pi
solver/CMakeLists.txt             a second static target, skeleton_solver_geometry, alias skeleton_solver::geometry
solver/CHANGELOG.md               one line under `### API changes` naming the eight headers
```

**Public, in namespace `skeleton_solver`.** `offset_time`, `edge_id`, `exterior_id`, `node_id`, `graph` and
`solve_result` are scope §1's.

`solver/include/skeleton_solver/geometry_error.h`

```cpp
enum class geometry_error_kind
{
    incomplete_result, invalid_offset, invalid_min_edge_length, untraceable_face,
    malformed_result, unsupported_floating_point_environment, // not upstream's: §5 questions 2 and 3
};
// invalid_mitre_tolerance is withdrawn with the mitre tolerance (SSC.D645)
struct geometry_error
{
    geometry_error_kind kind{};
    std::string detail; // for people; not a contract
};
```

`solver/include/skeleton_solver/offset_projection.h` — `OffsetProjection` and the types it serves

```cpp
struct offset_ring_vertex { vector2 position; edge_id bisector{}; };      // OffsetRingVertex
struct offset_ring                                                         // OffsetRing
{
    std::vector<offset_ring_vertex> vertices;  // no repeated closing vertex
    std::vector<exterior_id> segment_walls;    // segment i runs from vertex i to vertex i + 1, wrapping
};
enum class unclosed_chain_reason { no_successor, rejoined_mid_chain };
using chain_start = strong_value<struct chain_start_tag, vector2>;
using chain_end = strong_value<struct chain_end_tag, vector2>;
struct unclosed_chain
{
    unclosed_chain_reason reason{};
    std::vector<exterior_id> walls;   // in walk order
    std::vector<edge_id> bisectors;   // each segment's start, then the last segment's end
    chain_start start;
    chain_end end;
};
using cycle_segment_count = strong_value<struct cycle_segment_count_tag, int>;
using kept_segment_count = strong_value<struct kept_segment_count_tag, int>;
struct degenerate_cycle { std::vector<edge_id> bisectors; cycle_segment_count segments; kept_segment_count kept; };
struct offset_projection
{
    std::vector<offset_ring> rings;
    std::vector<unclosed_chain> unclosed_chains;
    std::vector<degenerate_cycle> degenerate_cycles;
};
```

`solver/include/skeleton_solver/strip.h` — `Strip`, its `frontage` named `wall_path` (amended by SSC.D682)

```cpp
using strip_boundary = strong_value<struct strip_boundary_tag, std::vector<vector2>>;  // clockwise; empty: no area
using strip_wall_path = strong_value<struct strip_wall_path_tag, std::vector<vector2>>; // the walls' polyline
struct strip
{
    std::vector<exterior_id> supporting_walls;    // in boundary order
    std::vector<double> supporting_weights;       // the graph's exterior weight of each, copied
    strip_boundary boundary;
    std::vector<std::vector<vector2>> holes;      // counter-clockwise
    strip_wall_path wall_path;
};
```

`solver/include/skeleton_solver/strip_options.h` — `StripOptions` without its corner policy (amended by SSC.D645), its
`sameLogicalStreet` named `same_run` (amended by SSC.D682)

```cpp
using min_edge_length = strong_value<struct min_edge_length_tag, double>;
using same_run_predicate = std::function<bool(exterior_id, exterior_id)>;         // empty: never merge
struct strip_options
{
    offset_time depth;
    std::optional<skeleton_solver::min_edge_length> min_edge_length;
    same_run_predicate same_run;
};
```

Upstream's `mitreTolerance` and `classifyCorner`, with `CornerContext` and `CornerAssignment`, are not ported: the
corner correction is withdrawn from this node (decisions 38 to 41, SSC.D645). `corner_assignment`, `strip_index`,
`frontage_length`, `corner_side`, `previous_side`, `next_side`, `corner_context`, `mitre_tolerance` and
`corner_classifier` go with it, and `wall_length` and `interior_angle`, which no public declaration now uses, move to
`wall_runs.h` in `skeleton_solver::detail` (amended by SSC.D682).

The function headers

```cpp
// node_offsets.h: computeNodeOffsets, computeMaxOffset
using node_offsets = std::vector<std::optional<offset_time>>;  // by node id; empty optional: no dating wall
using node_offsets_outcome = std::variant<node_offsets, geometry_error>;
using max_offset_outcome = std::variant<offset_time, geometry_error>;
[[nodiscard]] node_offsets_outcome compute_node_offsets(solve_result const& solved);
[[nodiscard]] max_offset_outcome compute_max_offset(solve_result const& solved);
// offset_wavefront.h: projectOffsetWavefront, with computeOffsetRings and computeOffsetRingsDetailed inside it
using projection_outcome = std::variant<offset_projection, geometry_error>;
[[nodiscard]] projection_outcome project_offset_wavefront(solve_result const& solved, offset_time offset);
// strip_decomposition.h: computeStrips
using strips_outcome = std::variant<std::vector<strip>, geometry_error>;
[[nodiscard]] strips_outcome compute_strips(solve_result const& solved, strip_options const& options);
// geometry_measures.h: CAP-18 (DIFF-14), as §5 question 4 recommends
using strip_area = strong_value<struct strip_area_tag, double>;
using ring_area = strong_value<struct ring_area_tag, double>;          // signed, clockwise negative
using boundary_scale = strong_value<struct boundary_scale_tag, double>;
[[nodiscard]] strip_area compute_strip_area(strip const& measured);
[[nodiscard]] ring_area compute_ring_area(std::span<vector2 const> ring);
[[nodiscard]] boundary_scale compute_boundary_scale(std::span<vector2 const> boundary);
```

**Private, in namespace `skeleton_solver::detail`.** Only what more than one file calls is shown (CPS.R72).

```cpp
// tolerance_constants.h, gains
inline constexpr double pi = 0x1.921fb54442d18p+1; // Math.PI
// direction_angle.h
using direction_angle = strong_value<struct direction_angle_tag, double>; // radians, in [-pi, pi], as Math.atan2's
[[nodiscard]] direction_angle compute_direction_angle(vector2 direction);  // Math.atan2(direction.y, direction.x)
// geometry_environment.h; geometry_fusion_probe.h declares one probe per geometry source, as fusion_probe.h does
[[nodiscard]] bool is_geometry_environment_supported(); // is_fp_environment_supported and every geometry probe
// geometry_checks.h
[[nodiscard]] std::optional<geometry_error> check_projectable(solve_result const& solved);
[[nodiscard]] std::optional<geometry_error> check_offset(offset_time offset);
[[nodiscard]] std::optional<geometry_error> check_graph_shape(graph const& solved);
[[nodiscard]] bool do_loops_tile(graph const& solved);
// geometry_error_text.h
[[nodiscard]] geometry_error make_geometry_error(geometry_error_kind kind); // its one fixed sentence
// index_checks.h, core's
[[nodiscard]] bool is_index_in(int index, std::size_t count);
[[nodiscard]] bool is_count_at_most(int count, std::size_t limit);
// vector_finiteness.h, core's
[[nodiscard]] bool is_vector_finite(vector2 vector);
// node_times.h: computeNodeOffsets past its check, and largestOffset over every present time
[[nodiscard]] node_offsets find_node_offsets(graph const& solved);
[[nodiscard]] offset_time find_largest_offset(node_offsets const& offsets);
// skeleton_faces.h: traceFace and its fallback
using face_trace = std::variant<std::vector<node_id>, geometry_error_kind>;
[[nodiscard]] face_trace trace_face(graph const& solved, exterior_id wall);
// face_clipping.h: makeCrossingLookup, clipFaceToDepth, dropRepeatedVertices
struct face_point { node_id node; vector2 position; offset_time offset; };
struct crossing_cache { offset_time depth; std::map<std::pair<int, int>, vector2> crossings; }; // by (low, high) node
[[nodiscard]] std::vector<vector2> clip_face(std::span<face_point const> face, crossing_cache& crossings);
[[nodiscard]] std::vector<vector2> drop_repeated_vertices(std::span<vector2 const> ring);
// tile_union.h: unionOfTiles and stitchContours
[[nodiscard]] std::vector<std::vector<vector2>> unite_tiles(std::span<std::vector<vector2> const> tiles);
// wall_runs.h: groupIntoRuns, mergeShortRuns, interiorAngleAt, exteriorEdgeLength
using wall_run = std::vector<exterior_id>;
using incoming_wall = strong_value<struct incoming_wall_tag, exterior_id>;
using outgoing_wall = strong_value<struct outgoing_wall_tag, exterior_id>;
using wall_length = strong_value<struct wall_length_tag, double>;
using interior_angle = strong_value<struct interior_angle_tag, double>;  // radians, in (0, 2 pi]
[[nodiscard]] std::vector<wall_run> group_runs(graph const& solved, same_run_predicate const& same_run);
[[nodiscard]] std::vector<wall_run> merge_short_runs(graph const& solved, std::vector<wall_run> runs,
                                                     skeleton_solver::min_edge_length floor);
[[nodiscard]] interior_angle compute_interior_angle(graph const& solved, incoming_wall incoming,
                                                    outgoing_wall outgoing);
[[nodiscard]] wall_length compute_wall_length(graph const& solved, exterior_id wall);
// corner_transfer.h, applyCornerCorrection and all it calls: withdrawn (SSC.D645)
```

Node 7's `find_dating_wall`, `distance_to_wall_line` (`wall_time.h`), `find_loop` and `get_adjacent_exterior_edge`
(`exterior_graph.h`) are used as node 7 §1 declares them.

The roster's source files and their declarations are amended to unit G1's file split after its cycle 2 style review, as
SSC.D320 holds a roster that names a header to fix its declarations.

## 2. Decisions / Specification

### What is this node's

1. **This node owns the readers of a finished graph that upstream exports beside recursion**, and the rest go
   elsewhere:

   | Upstream | Node |
   |---|---|
   | `computeNodeOffsets`, `computeMaxOffset`, `projectOffsetWavefront` with `computeOffsetRings` and `computeOffsetRingsDetailed`, `collectAliveBisectors`, `SIMULTANEITY_RELATIVE_TOLERANCE`, `computeStrips` and all it calls but the corner correction, `Math.atan2` (node 5 1), CAP-12, CAP-13 but its mitre tolerance and corner policy, and CAP-18 | 10 |
   | `distanceToWallLine`, `datingWallOf`, `loopOfExteriorEdge`, `adjacentExteriorEdge` | 7's declarations, used here |
   | `subdivideRecursively`, `makeMergeGroupPredicate`, the clamps, `ensureClockwise`; drawing rings, strips and trees in the demos | 11 |
   | The corner correction: `applyCornerCorrection` and all it calls, `mitreClassifier`, `CornerContext`, `CornerAssignment`, and `StripOptions`' `mitreTolerance` and `classifyCorner` | not ported; corner handling, if any, is node 15's own design (SSC.D645) |
   | Parcels, an original design from the user's framing and not a port of `sliceStrip` (SSC.D645), with DIFF-19's check of a strip's weights | 15 |
   | `requireSingleLoopResult` and its tree consumers | out of the first release (DIFF-11) |

   (amended by SSC.D645)

   Where this node's name for a ported part differs from upstream's street vocabulary, the name is geometric and
   upstream's stays beside it, so the port is traceable (amended by SSC.D682):

   | Upstream | Here |
   |---|---|
   | `Strip.frontage`, "the street-facing polyline" | `strip::wall_path`, of type `strip_wall_path`: the polyline of the strip's supporting walls |
   | `StripOptions.sameLogicalStreet`, of type `SameLogicalStreetPredicate` (upstream's recursion names it) | `strip_options::same_run`, of type `same_run_predicate`: whether two adjacent walls are in one run |
   | `groupIntoRuns` and `mergeShortRuns` with their loop helpers, `interiorAngleAt` and `exteriorEdgeLength`, whose runs upstream calls "logical streets" | `wall_runs.{h,cpp}`, its runs of type `wall_run` |

2. **Geometry is a second static target, `skeleton_solver_geometry` aliased `skeleton_solver::geometry`, linking core
   publicly**, its sources in `solver/src` beside core's so that one include path still builds `solver/` as plain
   sources (scope 45), and nothing in core includes, links or names it (scope §1). Its names live in `skeleton_solver`
   and `skeleton_solver::detail`, as core's do: `skeleton_solver::geometry` names the target *(interpretation of scope
   §1, whose `skeleton_solver::core` is likewise a target)*.
3. **Each computing geometry source carries its fusion probe, and `is_geometry_environment_supported` joins them to
   core's check** (SSC.D175, foundation 8), as core's `is_fp_environment_supported` cannot name a source of a target
   above it. Each source enters the unity smoke and node 5's unity probe (node 7 49).
4. **The changelog records an API addition with no output change, and the version stays `0.1.0-dev`**, as nothing
   computed these before; the smoke includes each new header.
5. **One public entry projects the wavefront** (LE.R3, DIFF-65): `computeOffsetRings` and `computeOffsetRingsDetailed`
   are `projectOffsetWavefront` with parts discarded, so a ring's positions are its vertices' positions, and the
   exporter proves upstream's three agree (geometry proof 1).
6. **Three representations differ from upstream's and change no value** (DIFF-65): a ring holds its segments' walls
   beside its vertices, as each upstream segment is that wall and two of the ring's own vertices; the projection does
   not echo the offset; and the node-offset table is indexed by node id (§5 question 5).
7. **The pun check covers every struct and parameter list of §1** (scope 68, CPS.R70), with one exemption:
   `same_run_predicate`'s two `exterior_id`s are the two operands of one relation, as upstream's `(edgeIdA, edgeIdB)`
   are (amended by SSC.D682).

### Preconditions and errors

8. **Every failure is a returned `geometry_error`, and no public function throws, asserts or aborts on caller data**
   (scope 13, 14, DIFF-57); `detail` is one fixed sentence per kind (node 6 9).
9. **Each entry checks in this order, and stops at the first failure**: the environment, `complete`, its arguments in
   upstream's order, the graph's shape; then `compute_strips` returns no strip when the graph has no exterior edge, and
   only then requires the loop table to tile the exterior ids.
10. **The environment is `is_geometry_environment_supported`**, false being `unsupported_floating_point_environment`
    (§5 question 2).
11. **`complete` false is `incomplete_result`**, which is all of upstream's `requireProjectableResult` here, because the
    merged result that has no solver context is refused before solving (DIFF-02) *(interpretation)*.
12. **An offset or a depth is refused as `invalid_offset` exactly when `!(value >= 0)`**: NaN and every negative are
    refused, -0 is accepted, and +infinity is accepted and projects nothing.
13. **A present minimum edge length is refused as `invalid_min_edge_length` when `!(value >= 0 && is_finite(value))`.**
    Zero merges nothing. The mitre tolerance and its `invalid_mitre_tolerance` are withdrawn with the corner correction
    (amended by SSC.D645).
14. **The graph's shape is malformed, `malformed_result`, when any index or count it holds is out of range or
    disagrees with another**: `num_exterior_nodes` negative or above the node or edge count, `exterior_weights` not
    that long, an in- or out-edge id outside the edges, an edge's source or present target outside the nodes, an
    exterior edge without a target, an edge count other than `num_exterior_nodes` plus the interior records, an
    interior record `k` whose id is not `num_exterior_nodes + k`, or a parent outside the exterior ids (§5 question 3)
    (amended by SSC.D372), and, for `compute_strips` alone and after its empty-graph return (9), a loop table that does
    not tile the exterior ids exactly once (amended by SSC.D281). `check_graph_shape` also refuses, as
    `malformed_result`, a graph holding a non-finite position, basis component, exterior weight or present
    `max_offset`, since a hand-built result is an input (SSC.D254) and node 7's results are finite by scope 47; a NaN
    `max_offset` that node 7 keeps from upstream as a known defect ([events](./single-loop-events-decisions.md) 14) is
    refused with the rest.
    The layer reads no edge `max_offset` for any result, its largest offset being the largest node time (19), and node
    7 returns an unbounded `max_offset` absent (DIFF-70), so node 7's results never carry an infinite one and pass,
    while a present non-finite one in a hand-built graph is still refused (amended by SSC.D290, SSC.D300).
    Geometry also refuses a graph whose extent is outside the solve's 2^-256 to 2^256, which only a hand-built one can
    be. The kind is fixed by the unit that adds it (amended by SSC.D613, SSC.D615).
15. **Absences upstream tolerates stay tolerated**: an interior edge without a target is skipped by the projection and
    by the faces, a node without a dating wall has no time, and a face point without a time reads +0, as `?? 0` does.
16. **`untraceable_face` is the geometric fallback walk's failure** (DIFF-58): a node with no neighbour, an arrival its
    neighbour list lacks, or a walk past its bound.

### Node times

17. **An exterior node's time is +0, and an interior node's is `distance_to_wall_line` from its dating wall divided by
    that wall's weight**, the wall being `find_dating_wall`'s (node 7 34), and a node without one has none.
18. **The interior times are partitioned into simultaneous sets and each set takes one member's value** (DIFF-52,
    DIFF-56): values are grouped exactly, +0 and -0 being one key and every NaN one; the groups are sorted by
    `sort_stably` on `(a - b) < 0`; a set ends where the next value less the set's last exceeds the tolerance, the
    largest interior time (at least +0) times `arrival_moment_ulps * double_epsilon`; and the member taken is the one
    nearest the mean, the mean summed from 0 in ascending order and divided by the count, a later member winning only
    by a strictly smaller distance.
    Worked example: times 1, 1 + 2^-52 and 2 give a tolerance of 2^-45; the first two form one set, their sum
    2 + 2^-52 rounds to 2, so the mean is 1, and both nodes take 1.
19. **The largest offset is the largest present time by strict `>` from +0**, so a NaN never wins; `compute_max_offset`
    returns it over every node.

### The projection

20. **The projection is empty when the offset is at least the largest offset, or when no bisector is alive.**
21. **A bisector is alive unless `offset < birth || offset >= death`**, birth and death being its source's and target's
    times read from the one table, written so and never negated, so a NaN end leaves it alive, and one without a target
    or either time is skipped. Worked example: a bisector from a node at 0.5 to one at 1 is alive at 0.5 and not at 1,
    where the bisector born at 1 is alive.
22. **An alive bisector stands at `position_along_ray` from its source along its basis by `project_from_perpendicular`
    of its basis, its clockwise parent's basis and `(offset - birth) * that parent's weight`**, in that order.
23. **Each wall in id order collects its endpoints from the alive bisectors in interior-edge order**, an opening one for
    a bisector whose clockwise parent it is, before a closing one for a bisector whose widdershins parent it is, each
    along the wall at `dot(position - the wall's source, the wall's basis)`.
24. **The endpoints are sorted by `sort_stably` on: `is_truthy(d) ? d < 0 : (opening(a) - opening(b)) < 0`**, `d` the
    difference of their positions along the wall and opening counted 1, so at one place a closing precedes an opening.
    A pending opening is kept against a later one, and a closing pairs with it. Worked example: an opening at 0, a
    closing at 2 and an opening at 2 give the segment from the first to the closing, and the last stays pending.
25. **Rings assemble as upstream's do**: a segment's successor is the first segment starting at its end bisector; seeds
    run in segment order; a walk closes at its seed, or ends with `no_successor` or `rejoined_mid_chain`. A closed walk
    keeps the segments whose ends are not `are_same_point` within `arithmetic_same_point_box`; with fewer than three it
    is a degenerate cycle; otherwise vertex `i` is kept segment `i`'s start, and its segment ends at vertex `i + 1`, not
    at its own end.
26. **Rings are a flat list in seed order, with outer rings clockwise and rings round holes counter-clockwise**, as
    upstream returns them, and nothing renormalises their winding.

### The faces and their clip

27. **Every wall's face is traced, in id order, before any grouping, and a failure is the error**: from the wall's
    source along the wall, then by parentage, over the interior edges in order that name the wall as either parent,
    have a target and are no self-loop. At a node, of those edges other than the one arrived on: one is taken, none
    turns back along the arrival, and of several the smallest counter-clockwise turn is taken, each turn the difference
    of two `compute_direction_angle`s raised by `2 * pi` while at most 0, by strict `<`.
28. **A walk longer than twice the nodes plus eight falls back to the geometric walk** (DIFF-58): the exterior arcs,
    then the interior arcs with a target, each node pair once, neighbours sorted by `sort_stably` on angle, each step
    taking the neighbour after the arrival cyclically. The adjacency may be built only when the fallback runs, as only
    then do its values reach output (DIFF-65).
29. **A face point is inside the clip when its time `<= depth + clip_depth_epsilon`**, 1e-9 in caller units (DIFF-17).
30. **A crossing is computed once per node pair per call, from the lower node id to the higher**: span the higher time
    less the lower; fraction 0 for a zero span, else `(depth - low) / span`; at or below 0 the low position, at or above
    1 the high, else each coordinate `low + fraction * (high - low)`, so a NaN fraction interpolates (DIFF-61).
31. **A clipped face then drops repeated vertices by exact equality, -0 equal to +0, the wrap included.**

### Strips

32. **Runs are grouped per loop, in loop order** (DIFF-59): a loop of no edge has no run and one of one edge one run,
    with no call; otherwise the predicate is called once per edge in id order with that edge and
    `get_adjacent_exterior_edge` clockwise, an empty predicate standing for false with no call. All true is one run;
    otherwise runs start at the first edge whose predecessor did not merge.
33. **Short runs merge only for a present minimum above zero, per loop, while a loop keeps more than two runs**: each
    pass takes, over every short run in order, its predecessor's junction then its own, the bend `fabs(angle - pi)` by
    strict `<`, and joins the run after that junction to it; a run's length is its walls' `compute_hypotenuse_slow`
    lengths summed, and once summed it grows by the absorbed run's sum.
34. **An interior angle is `compute_direction_angle(after - vertex)` less `compute_direction_angle(before - vertex)`,
    raised by `2 * pi` while at most 0 and lowered while above it.** Worked example: the square (0, 0), (0, 1), (1, 1),
    (1, 0), wound clockwise, at (0, 1) gives 0 - (-pi/2) = pi/2, a convex corner; a reflex corner exceeds pi.
35. **A strip takes its run's clipped faces of three or more vertices; a run of one wall keeps that face as it is, and a
    longer run unites its faces**; the contours of negative `compute_signed_area` are outer and of positive area holes,
    zero being neither; the outer are sorted by `sort_stably` on area, most negative first, and the first is the
    boundary or none. Its weights are copied from the graph, and its wall path, upstream's `frontage`, is the first
    wall's source then each wall's target (amended by SSC.D682).
36. **Tiles unite by cancelling opposite directed segments** (DIFF-53, DIFF-55): a position's key holds each coordinate
    with -0 as +0 and every NaN as one; a key's point is the last one written under it; a segment cancels one reverse
    already counted, else counts once; keys keep their first insertion even when counted down to zero and back.
37. **Contours stitch in insertion order**: from each key, while it has targets left, its first target, then at each
    branch the sharpest clockwise turn, the smallest of the angle deltas raised into (0, 2 pi], by strict `<`; a walk
    that stops or passes the points plus two without closing is dropped, as upstream bounds it (CSAFE.R16), and a
    closed one is kept after dropping repeats if three or more remain.

### Corner correction, withdrawn, and the callback

Decisions 38 to 41 are withdrawn by SSC.D645: the corner correction moves to Parcels, node 15, because a corner rule
by wall-path length is land-use policy, which scope 7 places in Parcels so that a host not wanting it does not link it. Geometry offers
no corner policy before then, its strips are the clipped faces grouped and merged (35), and no register row is needed
for what the library does not offer. Node 11 passes no corner policy (recursive subdivision, §3). Their numbers stay for
citation; what each fixed is recorded below, in the names of SSC.D682, and binds nothing.

38. **Withdrawn (SSC.D645).** It fixed the classifier: the caller's, else upstream's mitre classifier when a tolerance
    was given, else no correction.
39. **Withdrawn (SSC.D645).** It fixed the corners' order: per loop between consecutive strips, with wall-path lengths
    measured once before the first corner.
40. **Withdrawn (SSC.D645).** It fixed the least wall-path length: the minimum edge length when present and above zero,
    else the boundary scale times 1e-9.
41. **Withdrawn (SSC.D645).** It fixed a transfer as upstream's `transferCorner`, step for step, with DIFF-60's
    crossing test.
42. **The same-run predicate is called in upstream's order and number, with upstream's arguments, and nothing else of
    the caller's is called**; the library holds no state across a call, so a predicate that throws, with exceptions on,
    leaves nothing behind (scope 15). It is the one callback, as the classifier is withdrawn (amended by SSC.D645,
    SSC.D682).

### Numbers and order

43. **Every operation, order and comparison is upstream's** (CSAFE.R16, node 5 5, 6, 10, node 7 44): `Math.hypot` is
    `compute_hypotenuse_slow` *(amended by SSC.D314)*, `Math.abs` is `std::fabs`, `Math.min` and `Math.max` are
    `minimum` and `maximum`, a number as a condition is `is_truthy`, and a comparison written out stays written out.
44. **`compute_direction_angle` is the pinned runtime's `Math.atan2`, bit for bit, owned by the library** (scope 26, 47,
    DIFF-47), in a guarded source with its probe, and proved by vectors (geometry proof 5); its source is §5 question 1:
    V8 13.6.233.10's `v8::base::ieee754::atan2` of `src/base/ieee754.cc`, with that file's `atan`, compiled with
    floating-point contraction off, and its notice is Sun Microsystems' 1993 notice with V8's BSD 3-clause text
    (amended by SSC.D268).
45. **Each tolerance keeps upstream's value, space and name** (DIFF-17): `clip_depth_epsilon` is 1e-9, absolute as
    upstream states, declared in the one source that reads it. The corner correction's three tolerances, upstream's
    `FRONTAGE_SCALE_FRACTION` and the cut-fraction and segment-cross-sine epsilons, are withdrawn with it and named
    nowhere here (amended by SSC.D645, SSC.D682).
46. **No order that reaches output comes from a container's own, and no standard algorithm or container compares a
    double** (scope 32, foundation 9, node 7 46, 47): maps are keyed by ids or by keys of bit patterns, walked in
    insertion order, and every sort is `sort_stably` (scope 31, DIFF-67).

### What rests on node 7, and what waits

47. **The layer is a function of `graph` and `complete` alone**, as upstream's reads nothing else of the result, so
    on one graph its results equal upstream's bit for bit, and its tests read the oracle's recorded results and need no
    solve. Those tests read node 7's recorded results through node 7's own reading of a recorded `max_offset` of `inf`
    as absent (DIFF-70, node 7 proof 12), so the shape check (14) refuses none of them. It reads bases (22, 23), so over
    node 7's graphs, which equal upstream's bit for bit (node 7 40, node 7 proof 22) but for DIFF-70's `-0` set to +0,
    upstream's only `-0` being a basis component (SSC.F108), and its infinite `max_offset` set absent, which this layer
    never reads (19), parity holds modulo that normalisation; whether the `-0` moves a value of this layer is
    *(unmeasured)* (amended by SSC.D290, SSC.D300).
48. **Node 7's four helpers are written once, as node 7 §1 declares them**: whichever node builds first adds
    `wall_time` and `exterior_graph` with node 7's stage rows for them, and the other uses them; decision 14's check
    runs before any of them reads a caller's graph.
49. **Node 7's design is needed for three things alone**: that a result's graph is caller space after
    `denormalise_graph` (node 7 40), that `complete` is node 7 42's, and the four helpers' bodies.
50. **The parts wait as follows, and on nothing else** (SSC.D116):

    | Part | Waits on |
    |---|---|
    | the exporter's geometry data and the vectors | the user's answer to geometry proof §5 question 1 |
    | the C++ layer and its stage rows | node 6's public types, merged (they are), and node 7's four helpers by decision 48 |
    | the differential and invariant rows | the data, and the reader's geometry part |
    | the node's completion | a Linux `verify all` (SSC.D617) |

### Scalars by quantity

51. **Each scalar result is typed by the quantity it is, one `strong_value<Tag, double>` role per result** (CPS.R70,
    CPS.R71): `strip_area`, `ring_area` and `boundary_scale`; `direction_angle`, in radians over [-pi, pi], the range
    `Math.atan2` returns; and `interior_angle`, in radians over (0, 2 pi]. The two angles are two roles with two
    ranges, and each role wraps the double directly, never another role (SSC.D48). `compute_wall_length` returns a
    `wall_length` by the same rule. `interior_angle` and `wall_length` are `wall_runs`' own, in
    `skeleton_solver::detail`, as no public declaration uses them once the corner context is withdrawn (amended by
    SSC.D645, SSC.D682).
52. **Every function of §1 that returns or takes one of these quantities uses its type, and its body works on raw
    doubles inside its own source and wraps only at its boundary**, because `strong_value` has no arithmetic and no
    ordering (CPS.R71, SSC.D48): `compute_direction_angle` wraps `atan2`'s double once, on return, and
    `compute_strip_area` subtracts its holes' areas as doubles and wraps the difference.
53. **Arithmetic and comparison over these quantities read `.value` inside the one probed source that owns the
    operation, never an operator on the strong type** (CPS.R70, CPS.R71): `skeleton_faces` owns a face walk's turn,
    `2 * pi` added to a direction-angle difference, and the sort of a node's neighbours on angle (decisions 27, 28);
    `wall_runs` owns an interior angle's difference, the bend `fabs(angle - pi)` and the summed run lengths
    (decisions 33, 34); and `tile_union` owns the stitch's angle deltas (decision 37). `corner_transfer`'s mitre
    classifier and least wall-path length are withdrawn with decisions 38 to 41 (amended by SSC.D645, SSC.D682). The tiling check sums
    areas it computes itself, as raw doubles in the test (geometry proof 11), and the `measures` rows compare a result's
    `.value`. Whether a quantity may opt in to arithmetic or ordering is §5 question 7.

## 3. Deferred (explicitly out of scope)

- Drawing rings and strips in either demo: node 11, whose exit names the demos.
- Offsets, strips and their bars in unit space (DIFF-17), and the cures of the two notes: after parity,
  corrections apart (scope 25, SSC.D602).
- Recursion's merge predicate, clamps and trees: node 11.
- The tree consumers and `requireSingleLoopResult` (DIFF-11): out of the first release.
- A strip's weights checked when built by hand (DIFF-19): node 15, the reader of strips.
- The corner correction, upstream's β-strip rule by wall-path length, with its mitre tolerance and classifier: Parcels,
  node 15, whose own design decides corner handling, if any (SSC.D645).

## 4. Retirement

- None.

## 5. Questions, ruled by SSC.D267

| # | Question | Recommendation |
|---|---|---|
| 1 | Where does the owned `atan2` come from? | **Port V8 13.6.233.10's `v8::base::ieee754::atan2` of `src/base/ieee754.cc`, together with that file's `atan`** (amended by SSC.D268): V8 adapted it from fdlibm, in FreeBSD msun's variant, which has the `m &= 1` step in the `k > 60` branch that netlib 5.3 lacks. Its notice is added to `THIRD_PARTY_NOTICES.md` beside scope 5's three, carrying both Sun Microsystems' 1993 notice and V8's BSD 3-clause text and naming the file and the version, and a delegate is allowed one fetch of the notice text, as SSC.D113 allowed for PNPOLY. The port is compiled with floating-point contraction off. The vectors of geometry proof 5 decide: any differing bit is a porting bug. |
| 2 | Does Geometry check the floating-point environment? | **Yes, extending DIFF-06 to Geometry's entries**: its sources' fusion probes cannot join core's check (decision 3), and a host thread can change rounding between a solve and a projection. The register's DIFF-06 row is amended to say so. |
| 3 | Is a hand-built result with ids out of range refused? | **Yes, as `malformed_result`, a new deviation DIFF-69**: scope 14 forbids the undefined behaviour, and mimicking JavaScript's `undefined` at each read would copy upstream's mixture of skipping and `TypeError`. No solve produces such a result. |
| 4 | What do CAP-18's three helpers compute? | **Strip area as upstream's tests: the boundary's absolute area less each hole's; ring area signed, clockwise negative; boundary scale as `exteriorScale`: the bounding diagonal, 1 when it is not positive**, each area by `compute_signed_area`, the relative shoelace, so a far translation keeps it (DIFF-08's reason). Upstream exports none, so none is compared. |
| 5 | May the node-offset table be indexed by node id, where DIFF-56 follows upstream's map order? | **Yes, under DIFF-65**: every reader, upstream's included, looks a time up by node, and no other output reads the order. |
| 6 | Does "bit for bit, as recursion needs" cover what recursion does not call? | **Yes: every value of the layer** *(interpretation of scope 26)*, corner correction and minimum lengths included, with recursion's calls as the reason, and its queries in the values form. **Amended by SSC.D645: the corner correction is no longer the layer's, so parity covers the minimum lengths and not it.** |
| 7 | Does `strong_value` stay without arithmetic and ordering while node 10 types its results by quantity? | **Keep `strong_value` bare; type each result by role, as decisions 51 to 53 declare; and rule separately, later, whether a quantity may opt in to concrete arithmetic and ordering.** The cost: each use is an unwrap to `.value`, at every turn, bend, sort and sum of decision 53, and an opt-in policy touches CPS.R71, which gives a strong type no ordering and no arithmetic, and SSC.D48, which kept both out of `strong_value`. **Ruled later, SSC.D619: bare through node 12.** |
