---
title: "Recursive Subdivision: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-27
part_of: [standalone-solver-roadmap.md]
depends_on: [offsets-faces-decisions.md]
---

# Recursive Subdivision

This spec traverses node 11, Recursive subdivision, of the [roadmap](./standalone-solver-roadmap.md), under the
[scope spec](./standalone-solver-scope-decisions.md) ("scope n"). It builds Geometry's second layer: a region is solved,
cut into strips and residue rings at a fraction of its own maximum offset, and each of those is solved again, with every
failure recorded on its node. It also says what the two demos need to show a tree level by level. Its component spec,
[recursion proof](./recursive-subdivision-proof-decisions.md) ("proof n"), fixes the tests, invariants, issue note and
report that make the exit measurable: "this library's tree invariants hold over the rosters, depth fractions, merge
groups and levels on every supported platform, a report against upstream's trees is written, and both demos show a tree
level by level". **Amended by SSC.D706: this node left the parity milestone. It is built after node 14, held to this
library's own invariants, and compares upstream's trees by report, never as a gate; the export of upstream's tree data is
deferred to when the node is taken up.** Each fixes declarations (§1)
and behaviour (§2), without function bodies. [Offsets and faces](./offsets-faces-decisions.md) is "geometry n",
[boundary](./boundary-decisions.md) "node 6 n", [single-loop](./single-loop-decisions.md) "node 7 n",
[holed solver](./holed-solver-decisions.md) "node 8 n", and `DIFF-nn` a row of the
[register](./difference-register.md) or the [retirement spec](./reference-retirement-decisions.md).

Upstream is read at the pin `6ae0121`, in `packages/core/src/straight-skeleton`: `recursive-subdivision.ts`, with
`canonicalisation.ts`, `normalisation.ts`, `planar-geometry.ts`, `solve-entry.ts`, `step-driver.ts` and `ensureClockwise`
of `polygon-decomposition.ts`. Nothing was run. *(interpretation)* marks this writer's reading of an approved text or of
the TypeScript, *(inferred)* a reading not run, and *(unmeasured)* what was not tried. §5 records the six rulings, all
made (SSC.D576, D577, D580, D581, D584 and D586).

## 1. Type Roster

```text
solver/include/skeleton_solver/   recursive_options.h, region_node.h: types alone;
                                  level_specs.h, recursive_subdivision.h, region_tree.h: the functions
solver/src/                       level_specs.cpp, recursive_subdivision.cpp, region_tree.cpp, region_setup.{h,cpp},
                                  level_clamps.h; geometry_fusion_probe.h gains their probes
solver/CMakeLists.txt             skeleton_solver_geometry gains the sources
solver/CHANGELOG.md               one line under `### API changes` naming the five headers
demo/drawing/                     tree_scene.h, tree_class.h, tree_elements.{h,cpp}; panel_view.h gains fit_outline_view;
                                  the target links skeleton_solver::geometry
demo/skeleton_svg/main.cpp        gains the `tree` command
demo/interaction/                 session.h, solved_outcome.h, solve_worker.h and canvas_drawing.h amended
demo/viewer/                      tree_panel.cpp; panels.h gains draw_tree_panel
```

**Public, in namespace `skeleton_solver`.** `vector2`, `strip`, `strip_index`, `same_run_predicate`, `diagnostic`,
`input_refusal`, `geometry_error` and `perceptual_floor_length` are as their headers declare them at `ee5865a`, but
`same_run_predicate`, upstream's `SameLogicalStreetPredicate`, is as geometry §1 names it (amended by SSC.D682).

`solver/include/skeleton_solver/recursive_options.h`: `LevelSpec` and `RecursiveOptions`

```cpp
using depth_fraction = strong_value<struct depth_fraction_tag, double>;     // of the region's own maximum offset
using merge_group_size = strong_value<struct merge_group_size_tag, int>;
enum class segment_treatment { recurse, leaf };
enum class residue_treatment { recurse, courtyard };                         // upstream's 'recurse' and 'void'
struct level_spec
{
    depth_fraction depth;
    merge_group_size merge_group;
    segment_treatment segments{};
    residue_treatment residue{};
};
struct recursive_options
{
    std::span<level_spec const> levels;                  // outermost first; its length is the depth
    std::optional<perceptual_floor_length> perceptual_floor; // empty: default_perceptual_floor
};
```

`solver/include/skeleton_solver/region_node.h`: `RecursiveNode`, `RegionOutcome`, `RegionProvenance`

```cpp
using region_id = strong_value<struct region_id_tag, std::string>;           // "r0", "r0.3.1"
using region_level = strong_value<struct region_level_tag, int>;             // the root is 0
using ring_index = strong_value<struct ring_index_tag, int>;
struct root_region {};
struct segment_region { strip_index strip; };                                // into the parent's segments
struct residue_region { ring_index ring; };                                  // into the parent's residue_rings
using region_provenance = std::variant<root_region, segment_region, residue_region>;

using region_vertex_count = strong_value<struct region_vertex_count_tag, int>;
using region_area = strong_value<struct region_area_tag, double>;
using degeneracy_bar = strong_value<struct degeneracy_bar_tag, double>;      // caller units; 0 below three vertices
struct incomplete_solve { std::vector<diagnostic> diagnostics; };
using region_failure = std::variant<incomplete_solve, input_refusal, geometry_error>;
struct region_solved {};
struct region_declined { region_vertex_count vertices; region_area area; degeneracy_bar bar; };
struct region_failed { region_failure reason; };
using region_outcome = std::variant<region_solved, region_declined, region_failed>;

using handed_boundary = strong_value<struct handed_boundary_tag, std::vector<vector2>>;
using canonical_boundary = strong_value<struct canonical_boundary_tag, std::vector<vector2>>;
using canonical_area_drift = strong_value<struct canonical_area_drift_tag, double>;
struct region_node
{
    region_id id;
    region_provenance provenance;
    region_outcome outcome;
    region_level level;
    handed_boundary boundary;                    // clockwise, except a declined region's, which is as handed
    skeleton_solver::canonical_boundary canonical; // what the solve ran on
    canonical_area_drift drift;
    std::vector<strip> segments;
    std::vector<std::vector<vector2>> residue_rings;
    std::vector<region_node> children;           // segment children, then residue children: index i is id `<id>.<i>`
};
```

`solver/include/skeleton_solver/level_specs.h`

```cpp
using level_count = strong_value<struct level_count_tag, int>;
inline constexpr level_count min_recursion_levels{1};
inline constexpr level_count max_recursion_levels{3};
inline constexpr depth_fraction full_depth_fraction{1};
[[nodiscard]] std::vector<level_spec> clamp_level_specs(std::span<level_spec const> levels);    // clampLevelSpecs
[[nodiscard]] std::vector<level_spec> make_uniform_level_specs(level_count levels, merge_group_size merge_group,
                                                               depth_fraction depth, residue_treatment residue);
[[nodiscard]] bool is_last_level(region_level level, level_count levels);                       // isLastLevel
[[nodiscard]] same_run_predicate make_merge_group_predicate(merge_group_size merge_group);
```

`solver/include/skeleton_solver/recursive_subdivision.h`

```cpp
using subdivision_outcome = std::variant<region_node, input_refusal>;
[[nodiscard]] subdivision_outcome subdivide_recursively(std::span<vector2 const> outline,
                                                        recursive_options const& options);
```

`solver/include/skeleton_solver/region_tree.h`

```cpp
using region_ref = std::reference_wrapper<region_node const>;
[[nodiscard]] std::vector<region_ref> flatten_region_tree(region_node const& root);             // flattenRecursiveTree
[[nodiscard]] std::optional<region_ref> find_region(region_node const& root, region_id const& id); // findRegionById
```

**Private, in namespace `skeleton_solver::detail`.** Node 7's `make_normalisation` and `normalise_ring`
(`skeleton_normalisation.h`), `canonicalise_polygon` (`canonicalisation.h`), `is_clockwise`, `compute_signed_area` and
`compute_ring_perimeter` (`planar_geometry.h`), `compute_degenerate_area_bar` (`tolerances.h`) and
`default_perceptual_floor` (`tolerance_constants.h`) are used as merged.

```cpp
// level_clamps.h: clampLevels, clampDepthFraction, clampMergeGroupSize
[[nodiscard]] level_count clamp_levels(level_count levels);
[[nodiscard]] depth_fraction clamp_depth_fraction(depth_fraction depth);
[[nodiscard]] merge_group_size clamp_merge_group_size(merge_group_size merge_group);
// region_setup.h: rootNoiseFloor, canonicaliseRegion, degenerateRegionFailure, canonicalAreaDrift
using root_floor_length = strong_value<struct root_floor_length_tag, double>;  // caller units
inline constexpr double min_subdivision_extent = 0x1p-256;                     // Q2, SSC.D613: the solve's limit
inline constexpr double max_subdivision_extent = 0x1p256;                      // Q2, SSC.D613: the solve's limit
struct region_canonicalisation { noise_floor_length noise_floor; skeleton_solver::canonical_boundary canonical; };
[[nodiscard]] root_floor_length find_root_floor(std::span<vector2 const> outline, perceptual_floor_length floor);
[[nodiscard]] region_canonicalisation canonicalise_region(std::span<vector2 const> region, root_floor_length floor);
[[nodiscard]] std::optional<region_declined> screen_region(std::span<vector2 const> region, root_floor_length floor);
[[nodiscard]] canonical_area_drift compute_area_drift(std::span<vector2 const> region,
                                                      std::span<vector2 const> canonical);
```

**The demos, in namespace `skeleton_solver_demo`.**

`demo/drawing/include/skeleton_solver_demo/tree_scene.h` and `tree_class.h`

```cpp
using shown_level = skeleton_solver::strong_value<struct shown_level_tag, int>;
enum class tree_class { frame, segment, residue, declined, failed };
struct tree_scene
{
    std::vector<skeleton_solver::vector2> outline;     // as the caller gave it
    skeleton_solver::subdivision_outcome tree;
};
struct tree_level_counts { int regions{}; int solved{}; int declined{}; int failed{}; int segments{}; int rings{}; };
[[nodiscard]] std::vector<skeleton_solver::level_spec> make_demo_tree_levels();      // three levels, 0.6, group 2
[[nodiscard]] tree_level_counts count_tree_level(skeleton_solver::region_node const& root, shown_level level);
[[nodiscard]] std::string make_tree_level_line(shown_level level, tree_level_counts counts);
[[nodiscard]] std::string draw_tree_svg(tree_scene const& drawn);
```

`demo/drawing/include/skeleton_solver_demo/panel_view.h` gains

```cpp
[[nodiscard]] std::optional<panel_view> fit_outline_view(std::span<skeleton_solver::vector2 const> outline);
```

`demo/interaction/include/skeleton_solver_demo/`

```cpp
// session.h, a new member of session
struct tree_view
{
    bool shown{};
    std::vector<skeleton_solver::level_spec> levels{make_demo_tree_levels()};
    shown_level level;
};
// solved_outcome.h
struct solved_outcome
{
    solve_generation generation;
    skeleton_solver::stepped_solve_outcome outcome;
    std::optional<skeleton_solver::subdivision_outcome> tree; // was: absent; held only for a request that named levels
};
// solve_worker.h; was: request_solve(solve_worker&, solve_input)
[[nodiscard]] solve_generation request_solve(solve_worker& worker, solve_input input,
                                             std::vector<skeleton_solver::level_spec> tree_levels);
// canvas_drawing.h
[[nodiscard]] canvas_drawing compose_tree_canvas(session const& shown, canvas_view view);
```

## 2. Decisions / Specification

### What is this node's

1. **This node owns the driver, its clamps and its walks, and the rest stays where it is**:

   | Upstream | Where |
   |---|---|
   | `subdivideRecursively`, `makeMergeGroupPredicate`, `uniformLevelSpecs`, `clampLevelSpecs`, `isLastLevel`, `flattenRecursiveTree`, `findRegionById`, the `MIN_`, `MAX_` and `FULL_` constants | public here |
   | `clampLevels`, `clampDepthFraction`, `clampMergeGroupSize`, `childRegionId`, `ROOT_REGION_ID`, `FALLBACK_LEVEL_SPEC`, `rootNoiseFloor`, `canonicaliseRegion`, `degenerateRegionFailure`, `canonicalAreaDrift` | private here |
   | `LevelPolicy`, `RecursiveRun`, `SegmentOutcome`, `UniformLevelSpecsInput`, `SameLogicalStreetPredicate` | not ported: bodies' shapes, or `same_run_predicate` already (SSC.D682) |
   | `computeMaxOffset`, `computeOffsetRings`, `computeStrips` | node 10's, used as geometry §1 declares them |
   | regions, trees of the skeleton and spines | out of the first release (DIFF-11): the driver imports none |
2. **The layer is in `skeleton_solver_geometry`, and nothing in core includes, links or names it** (scope 9, geometry 2).
3. **Each computing source carries its fusion probe and enters the unity smoke** (geometry 3), and the smoke includes each
   new header.
4. **The changelog records an API addition with no output change, and the version stays `0.1.0-dev`**, as nothing computed
   these before.
5. **The pun check covers every struct and parameter list of §1's solver and demo declarations** (scope 68, CPS.R70), with
   one exemption: `tree_level_counts`'s counts, which only `make_tree_level_line` reads, by name.

### The entry

6. **`subdivide_recursively` checks in this order and stops at the first failure, each a returned `input_refusal`**: the
   environment, `is_geometry_environment_supported`, as `unsupported_floating_point_environment`; a present perceptual
   floor not finite and positive as `invalid_option` (DIFF-04); more than `max_input_vertices` vertices as
   `input_too_large` (DIFF-05); a non-finite vertex as `non_finite_vertex`, naming the vertex; and a bounding-box side
   above `max_subdivision_extent`, or not zero and below `min_subdivision_extent`, as `extent_out_of_range` (§5
   question 2, DIFF-72; amended by SSC.D613).
7. **Every other outcome of the root is a `region_node`**, including fewer than three vertices, no area and a solve that
   does not finish, as upstream returns a failed root (scope 9).
8. **Holes cannot be asked for, because the entry takes one loop by type**, so upstream's throw on a non-empty `holes` has
   no counterpart, and weights cannot be asked for either, as upstream's driver passes none to its solves.

### Levels

9. **The levels are clamped once, before the first solve**: an empty list is one level of full depth, group 1, `leaf` and
   `courtyard`; a longer list than `max_recursion_levels` loses the entries past it, none folded into the last.
10. **A depth fraction that is not finite, or is `<= 0`, becomes 1, and one above 1 becomes 1** (`clampDepthFraction`):
    0.6 stays 0.6, and 0 means full depth and not a small cut.
11. **A merge group below 1 becomes 1.** The type is `int`, where upstream's is a double floored with non-finite read as
    1: every whole group is representable and no value changes (DIFF-65) *(interpretation)*, since a group at least the
    edge count merges every edge either way.
12. **The merge predicate is `edge / group` by integer division on both ids, equal**, which for non-negative ids below
    2^21 is `Math.floor(a / b)`'s answer. Worked example: group 2 over five walls gives groups 0, 0, 1, 1, 2, so (0, 1)
    merges, (1, 2) does not, and the wrap (4, 0) does not.
13. **`make_uniform_level_specs` clamps its count to `[1, 3]` and gives every level `segment_treatment::recurse`**; the
    driver reads only `recursive_options::levels`.
14. **`is_last_level` is `level + 1 >= levels`.** At the last level both streams are terminal whatever the spec says:
    `recurse` there grows nothing.
15. **A node reads only the spec at its own level**, the region it was handed and never those it produces.

### The floor

16. **The root floor is measured once, in caller units**: `denormalise_length(make_normalisation(outline),
    perceptual_floor)`, on the outline as handed.
17. **A region's noise floor is `normalise_length(make_normalisation(region), root_floor)`, and its perceptual floor is the
    caller's, untouched, so the two solve options differ** (upstream's S47 and T6). Worked example: floor 1e-6 on a root
    of side 1 gives a root floor of 1e-6, and a region of side 0.5 has `to_unit_scale` 2, so its noise floor is 2e-6 and
    its perceptual floor stays 1e-6.
18. **The canonical ring is the caller's own coordinates filtered through `canonicalise_polygon`'s `index_remap`, over the
    clockwise region normalised, with no pins**, and is never read back from the solved graph: the centring does not
    invert exactly, and this makes the drift exactly +0 where nothing was removed.

### One region

19. **The degeneracy screen runs first, on the region as handed**: fewer than three vertices declines with area 0 and bar
    0; otherwise the area is `fabs(compute_signed_area)` and the bar `compute_degenerate_area_bar(root floor,
    compute_ring_perimeter)`, the root floor in caller units standing as that function's floor (upstream's T23), and
    `area < bar` strictly declines. Worked example: a rectangle 1 by 1e-7 as the root at the default floor has root floor
    1e-6, perimeter about 2 and bar about 1e-6, and its area 1e-7 declines; a 1 by 1 square's area 1 does not.
20. **A declined node keeps the region as handed, unreversed, as its `boundary` and its `canonical`, with drift +0 and no
    segment, ring or child.**
21. **An undeclined region is made clockwise by `is_clockwise`, reversed otherwise, before anything reads it.** Strips and
    rings arrive clockwise, so this acts only on the root's raw input.
22. **The canonical ring is computed before the solve and stays on the node whatever the solve does**, and the drift is
    `fabs(area - fabs(canonical area)) / area`, both by `compute_signed_area`, with +0 where the area is 0, as upstream's
    is NaN there (§5 question 2).
23. **The region is solved by the public `solve_skeleton` with its two floors**, winding left at `normalise`, and holds no
    other option.
24. **A region fails as `region_failed`, with no segment, ring or child**, and the reason is the first that applies: a
    refusal of the solve as `input_refusal`; `complete` false as `incomplete_solve` with the result's diagnostics in
    order; or a `geometry_error` from the calls below, in their order.
25. **The depth is `compute_max_offset` times the level's fraction, then `compute_strips` with that depth and the level's
    predicate and no other option, then the residue**, as upstream's `divideRegion`.
26. **The residue is empty without a call when the fraction is at least `full_depth_fraction`**; otherwise it is the
    vertices' positions of `project_offset_wavefront`'s `rings`, ring by ring, discarding the chains and cycles as
    `computeOffsetRings` does.
27. **A failed or declined region never stops its siblings or its parent** (scope 9): each child is computed whole, in
    order.

### The streams and the ids

28. **Segment children grow where the level is not last and its `segments` is `recurse`, one per strip in order**, and
    residue children likewise from `residue` and the rings. A strip's empty boundary gives a declined child, never a gap.
29. **A child's region is its strip's `boundary` alone**: the strip's holes stay on the parent's strip and reach no solve,
    as upstream's driver passes `segment.boundary`.
30. **The root's id is `r0`, and a child's is `<parent>.<i>`, `i` its place in `children`**: segment children first, then
    residue children numbered on from the number of segment children that exist. Worked example: three strips and two
    rings, both recursing, give `r0.0`, `r0.1`, `r0.2`, `r0.3`, `r0.4`; with `leaf` the same two rings are `r0.0` and
    `r0.1`, with provenance `residue_region` rings 0 and 1.
31. **`flatten_region_tree` walks the node first, then each child in order**, which is upstream's order with its two lists
    concatenated, and `find_region` is a scan of that walk, as upstream's, so a path that does not exist finds nothing.

### Representation

32. **Three representations differ from upstream's and change no value** (DIFF-65): one `children` list in id order in
    place of `children` and `residueChildren`, the provenance telling the streams apart; no `parentId`, which the id and
    the walk hold; and no `failure` sentence, since `region_outcome` holds its parts, `detail` is no contract (DIFF-12),
    and the proof compares by class.
33. **`region_failed`'s `input_refusal` holds the solve's refusal as it is**, including the library's own kinds, so a
    region upstream solves and this library refuses is visible as such (DIFF-02, DIFF-03, DIFF-66, DIFF-68; §5 question
    1, ruled by SSC.D576). A tree records whatever is still refused as `region_failed`, and after the
    [self-contact check](./self-contact-check-decisions.md) that leaves a crossing, and a contact
    that does not separate the outside only where it is exact or past (SSC.D606, SSC.D607).

### Numbers

34. **Every operation, order and comparison is upstream's** (geometry 43, 46): no standard algorithm or container compares
    a double and `Math.abs` is `std::fabs`. Agreement with upstream's trees is read by the report, never as a gate
    (amended by SSC.D706).
35. **This layer settles no double and rounds nothing**: each child receives the bits of its parent's strip or ring,
    so a child's region is exactly its strip, and a -0 or other bit in a strip is node 10's to have and to record
    (geometry 47). *(amended by SSC.D706: the reason is this library's own invariant and determinism, no longer tree
    parity with upstream)*

### The seams this rests on

36. **On node 10, which is unbuilt past its types, this spec assumes exactly these**: `compute_max_offset`,
    `project_offset_wavefront` and `compute_strips` as geometry §1 declares them, none of their headers being merged at
    `ee5865a`; `strip.boundary` clockwise and empty when it has no area (geometry 35); each error a `geometry_error` with
    the kinds merged in `geometry_error.h`; and that each call may repeat its own environment check. A change to any of
    these amends this spec.
37. **On node 7, which is complete, this spec assumes what `solve_skeleton` does at `ee5865a`**: `solve_options` carries
    both floors; a noise floor of zero is valid (node 6 12); and a floor restated to a non-finite value is refused as
    `invalid_option`, reachable only past the screen for a region smaller than any the corpus holds *(inferred)*.
38. **On node 8, this spec assumes only that it adds paths for a step of several rings and changes no other bit** (node 7
    2). A region is one loop, but a step can still hold several rings, as DIFF-71's comb shows, and node 7 refuses such a
    step as `several_rings` where upstream goes on, so a region can differ from upstream until node 8 lands: proof 24
    counts those apart. No other part of node 8 reaches a tree, as `solve_skeleton` receives no holes here.
39. **The parts wait as follows, and on nothing else**, and this table governs over the front matter's `depends_on`
    (SSC.D620, amended by SSC.D706):

    | Part | Waits on |
    |---|---|
    | the exporter's tree data | deferred to when the node is taken up, whose spec rules whether it is written and in which form (SSC.D706) |
    | the C++ layer and its stage rows | node 14's hardening (SSC.D706); geometry's `compute_max_offset`, `project_offset_wavefront` and `compute_strips`; the [self-contact check](./self-contact-check-decisions.md), which lands ahead of node 12 for its own worth (SSC.D576, SSC.D706) |
    | the invariant, prefix, exhibit, refusal and stage rows | the C++ layer |
    | the report against upstream's trees | the C++ layer and the deferred data; it gates nothing (SSC.D706) |
    | the demos | the C++ layer |
    | the node's completion | the invariant rows green outside the named reds, the report written, and a Linux `verify all` (SSC.D617, SSC.D706) |

### The headless demo

40. **`skeleton_svg tree <case file> <svg file>` draws a tree beside the existing two-path command**, whose output does not
    change; it reads loop 0 and the perceptual floor of the case's input, and a case of holes or a refused input exits
    `unread_input` with its line.
41. **The tree of a picture is `make_demo_tree_levels`**: three levels, fraction 0.6, group 2, both streams recursing, so
    one picture shows strips and residue at each level.
42. **The picture has one panel per level of the tree**, fitted by `fit_outline_view` on the root outline so the panels
    align, each with the root outline as `tree_class::frame`, and `make_tree_level_line` beneath it.
43. **A panel draws every node at its level**: a solved node's strip boundaries and holes as `segment` and its rings as
    `residue`; a declined node's boundary as `declined`; a failed node's as `failed`. `tree_class` has a key of its own, so
    no existing picture moves a byte.
44. **A refused root draws the outline where it can be fitted, and the refusal's kind.**
45. **The picture check draws the 60 `single` cases' trees into `build/<preset>/pictures/trees`, under the rule that every
    preset's pictures are byte-identical**, which makes every preset prove a whole tree's bits as far as a picture prints
    them, and `render` shows them on its page. The implementing change edits `CLAUDE.md`'s Commands to say so.
46. **The drawing target links `skeleton_solver::geometry`**, and `solver/` gains nothing for it.

### The interactive demo

47. **A `Tree` panel switches the canvas between the skeleton and `tree_view`**, and while a tree shows, the step bar and
    the skeleton's drawing do not apply; every other panel stays.
48. **The panel shows one row per level of `tree_view::levels`**: depth fraction, merge group, segments and residue, with a
    level added or removed within `[1, 3]`, a last level's treatments disabled by `is_last_level`, and each row's
    `make_tree_level_line`.
49. **The shown level is chosen by one stepper from 0 to the deepest level**, and `compose_tree_canvas` draws that level by
    decision 43's classes with the root outline beneath, in the existing `canvas_stroke`s.
50. **The tree is computed on the solve worker, after the solve, under the same generation**: a new edit supersedes a tree
    as it does a solve, the last tree stays dimmed meanwhile (as the skeleton does), and a request names no levels when no
    tree shows, so the skeleton's path costs nothing new.
51. **An input of more than one loop shows one line saying that a tree takes one loop, and draws nothing**, since the driver
    takes one by type.
52. **An opened case's tree is always solved live**, as the oracle's case files hold no tree and `tests/oracle/trees` is not
    a viewer input.
53. **`viewer check` gains one frame with a tree shown, its level stepped once**, and no other check. Neither demo draws a
    spine, a region inspector, territory tints or parcels.
54. **The node closes with a person seeing it**: the lead gives the user `render`'s page and `viewer run` once, as node 4's
    35 does.

## 3. Deferred (explicitly out of scope)

- Recursion through holes, or past three levels: candidates after this node (scope, `Deferred`). Upstream supports
  neither.
- A cure of the root-floor question: after parity, unless ruled a correction (scope 25, SSC.D602).
  This node only records it and holds its red tests. *(amended by SSC.D706: the node is now built after parity, so
  whether it cures the question or only records it is an open question for its restart)*
- `computeNodeOffsets`, corner policies, minimum edge lengths and mitre tolerances on a level: upstream's driver passes
  none, and the exit does not ask for them.
- Region inspection, picking a region on the canvas, spines and level tints in either demo: the exit asks for a tree level
  by level, and they are not needed to see one (accepted by the user, SSC.D620).
- Unit-space strips: DIFF-17, adopted at node 12 (SSC.D615), which now precedes this node (SSC.D706): how the report
  against upstream's trees reads that row is an open question for the node's restart.

## 4. Retirement

- Node 7's `several_rings` is narrowed by node 8, not here. The parity check's `awaiting` tree count leaves with it (proof
  24). *(amended by SSC.D706: node 8 is complete, and no tree half of the parity check gates this node)*

## 5. Rulings

| # | Question | Recommendation, as ruled | Alternative, not taken |
|---|---|---|---|
| 1 | **Ruled by the user, SSC.D576, 2026-12-24: the recommendation, over the self-contact check narrowed first (SSC.F161, SSC.F162), with that check's test fixed by SSC.D586.** A region this library's outline rules refuse (DIFF-02, DIFF-03, DIFF-66, DIFF-68) where upstream goes on: how does a tree handle it? A merged strip's boundary can pass through one skeleton node twice, and a face can hold sub-floor vertices, so `outline_touches_itself` may fire in a tree where no root does *(inferred)*. How often is *(unmeasured)*: nothing has run both sides. | **Keep one solve entry. The node records the refusal as `region_failed`, and the comparison checks its head bits and skips its subtree as excused under that row**, which is scope 48's "outside the registered deviations". DIFF-02 costs nothing, since upstream's merged result also fails there (`computeMaxOffset` needs a context). The lead stops and asks again if excused nodes exceed 1% of the uniform grid once measured. **Amended by SSC.D620: named excusals, none expected, and no 1%. Amended by SSC.D706: the comparison is the report against upstream's trees, never a gate, and an excused node is a line of it.** | A private solve path with those rules off, for this driver alone: bit-for-bit without excuse and a stronger differential, at the cost of a flag in the pipeline and of feeding on outlines that scope 21 rules unfit, and of two meanings of "solved". |
| 2 | **Ruled by the user, SSC.D577, 2026-12-24, as recommended.** Measured at the pin: drift is 0 on squares to side 2^511, and NaN at 2^513 and on a NaN or infinite vertex. A new deviation, DIFF-72: scope 47 allows no NaN or infinite public double, and upstream's node can hold them: NaN drift on a non-finite root or an area of 0, and an infinite area or bar above about 2^512. What is done? | **Refuse a non-finite root as `non_finite_vertex` and a bounding side above 2^500 as `extent_out_of_range`, before any node exists, and set the drift to +0 where the area is 0.** With 2^20 vertices at most, 2^500 keeps every area and perimeter in any region of that box finite. None of the corpus is near it *(inferred)*. **Amended by SSC.D613: the limit is the solve's, 2^-256 to 2^256.** | Keep upstream's failed root and make `drift`, `area` and `bar` optional on the node: closer in shape to upstream, with absent-value handling at every reader for inputs no one wants. |
| 3 | **Ruled by the user, SSC.D580, 2026-12-24, as recommended.** Above 5 MB the size returns to the user before it is committed. How much tree data is committed, and in which form? See proof §2, "Size", for the sums. | **Per-node digests over the grid, with values for a few small trees, about 3.5 MB, agreed up to 5 MB** (7% on today's 50 MB). **Deferred by SSC.D706: no tree data is exported now, and the node's spec rules its size and form when the node is taken up.** | Values everywhere, about 40 MB *(inferred)*, doubling the oracle; or one digest per tree, about 50 KB, which cannot say where a tree first differs. |
| 4 | **Ruled by the user, SSC.D581, 2026-12-24, as recommended.** Does this spec's `depends_on` name node 8? The roadmap's table says "Nodes 7, 8 and 10, by roadmap order", and that order binds nothing. | **It names node 10 alone, so the driver, data and demos can start before node 8 lands; completion waits on node 8** (decision 39), as a region's several-ring step is all that reaches it. **Amended by SSC.D706: node 8 is complete, and the C++ now follows node 14.** | `depends_on` node 8's spec too: simpler to state, and the reports then show this node blocked until node 8, which is `proposed`. |
| 5 | **Ruled by the user, SSC.D584, 2026-12-24, as recommended.** The four exhibits are not four defects. Upstream retired the first (its F38a, by its F55) for `r0.3.1`, though its `r0.1.3` at the demo floor is *(unmeasured)* at the pin; the near-flat rectangle has no coordinates upstream; seed 15838's drift is live; and the sliver-ratio table is a condition on a future cure, not a wrong result. Which rows exist? | **One issue note, `ISSUE-root-floor-reconciliation.md`, and proof 13's rows**: two drift rows red, the first exhibit as a property row that is red or green as its first run shows, and the ratio carried as the note's condition with no row of its own, as a row with no wrong result to name would be a pin. The near-flat rectangle is built here from upstream's description. | Four notes and four forced rows, as the roadmap's wording could be read: two of them would assert nothing a defect makes wrong. Or leave the near-flat rectangle out until upstream commits one. |
| 6 | **Ruled by the user, SSC.D586, 2026-12-24, as recommended.** "The rosters" of the exit: upstream's driver refuses holes and takes no weights. Which cases? | **`single` alone, all 60: upstream's `FULL_CORPUS`, which its census sweeps.** The `holed` outlines alone and the `weighted` outlines unweighted add no path of this driver. | Add those outlines as more polygons, about 33 cases by 12 cells: a little more conformance, and a tree no upstream test or caller asks for. |
