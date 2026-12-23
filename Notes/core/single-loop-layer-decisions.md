---
title: "Single-Loop Layer: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-22
part_of: [single-loop-events-decisions.md]
verified_by: [skeleton.solve_stages, skeleton.solve_steps]
---

# Single-Loop Layer

This spec holds the links of a layer and the generic layer, split from the
[events spec](./single-loop-events-decisions.md) ("events n"), whose declarations it uses. Its decisions keep the
numbers they had there, 54 to 71. The TypeScript at `206b78d9c5604c3f42eea67ad9ea30da7d26be00` is the source of each
body, and a decision here fixes what a port could get wrong: a direction, a tie, an order, a signed zero or a state that
is seen later.

## 1. Type Roster

All in `skeleton_solver::detail`. `[[nodiscard]]` is on every function that returns a value and is omitted here.

`solver/src/layer_links.h`

```cpp
struct pending_birth { bisection born; wavefront_links links; bool is_pending{true}; };
struct division { exterior_id wall; vector2 position; birth_token after; };
using clockwise_successors = strong_value<struct clockwise_successors_tag, std::map<int, birth_token>>;
using widdershins_successors = strong_value<struct widdershins_successors_tag, std::map<int, birth_token>>;
struct layer_links                                                 // LayerLinks; holds no state by reference
{
    std::vector<pending_birth> births;                             // by token, which is creation order
    detail::clockwise_successors clockwise_successors;             // by retired bisector
    detail::widdershins_successors widdershins_successors;
    std::map<int, division> divisions;                             // by the token before the cut
};
struct split_strike { instigator_id instigator; wavefront_segment segment; vector2 position; };
struct merge_gap                                                   // MergeGap
{
    last_arrival_id last_arrival;
    first_departure_id first_departure;
    clockwise_parent_id clockwise_wall;
    widdershins_parent_id widdershins_wall;
};
step_result<birth_token> link_pair_collapse(solver_state& state, layer_links& layer, collapse_sides sides,
                                            bisection born);
std::array<birth_token, 2> link_vertex_to_vertex(solver_state& state, layer_links& layer, colliding_edges pair,
                                                 std::array<bisection, 2> born);
std::array<birth_token, 2> link_split(solver_state& state, layer_links& layer, split_strike strike,
                                      std::array<bisection, 2> born);
birth_token link_merge_gap(solver_state& state, layer_links& layer, merge_gap gap, bisection born);
void link_birth(solver_state& state, layer_links& layer, birth_token token, edge_id born);
int measure_partition_arc(solver_state const& state, layer_links const& layer, birth_token token);
std::vector<birth_token> find_births_closed_at_one_node(solver_state const& state, layer_links const& layer);
std::vector<birth_token> find_droppable_births(solver_state const& state, layer_links const& layer,
                                               std::span<birth_token const> candidates);
void settle_layer(solver_state& state, layer_links& layer);
```

`solver/src/vertex_event.h`, then the types alone of node 8's `cross_ring_runs.h` and `third_fronts.h`, then
`whole_events.h` and `collision_handling.h`, each from its trailing comment; on node 7 `meeting` is empty and
`bear_whole_merge` bears the ring placement through `bear_merge` (amended by SSC.D275), then retires the termination's
arrivals once, after its dispatch and whichever placement bore, which `bear_merge` itself never does; a cross-ring
placement, which only node 8 builds, is refused as `several_rings` before anything changes (amended by SSC.D393)

```cpp
using merge_arrivals = strong_value<struct merge_arrivals_tag, std::vector<edge_id>>; // vertex_event.h
struct ring_arrivals { wavefront_ring ring; merge_arrivals arrivals; };
using merge_run = strong_value<struct merge_run_tag, std::vector<edge_id>>; // contiguous, in its ring's clockwise order
std::vector<merge_run> find_contiguous_runs(wavefront_ring const& ring, std::span<edge_id const> members);
std::vector<merge_gap> make_merge_gaps(graph const& solved, std::span<merge_run const> runs);    // mergeGaps
std::vector<birth_token> bear_gaps(solver_state& state, layer_links& layer, std::span<merge_gap const> gaps,
                                   node_id source);                                             // bearGaps
std::vector<birth_token> bear_merge(solver_state& state, layer_links& layer, ring_arrivals const& met, node_id source);
                                                                     // bisectionsForMerge: links every gap, retires nothing
using cross_ring_runs = std::array<merge_run, 2>;                      // cross_ring_runs.h; two rings' runs
using merge_placement = std::variant<wavefront_ring, cross_ring_runs>; // node 7 places every merge on one ring
using facing_gap = strong_value<struct facing_gap_tag, int>;           // third_fronts.h; an index into the gaps
struct third_front_cut { std::vector<merge_gap> gaps; facing_gap facing; wavefront_segment segment; };
struct third_front { std::vector<collision_event> splits; std::optional<third_front_cut> cut; }; // no cut: refused
struct merge_termination { merge_arrivals arrivals; node_id node; }; // whole_events.h
struct whole_merge { coincident_merge merge; merge_placement placement; std::optional<third_front> meeting; };
step_result<std::optional<std::vector<whole_merge>>> find_whole_events(solver_state const& state,
    std::span<wavefront_ring const> rings, std::span<collision_event const> events);
step_result<std::vector<birth_token>> bear_whole_merge(solver_state& state, layer_links& layer,
    whole_merge const& whole, merge_termination const& at); // the layer's only bearing of a whole merge, then the retire
step_result<std::vector<birth_token>> handle_collision_event(solver_state& state, layer_links& layer,
                                                             collision_event event); // collision_handling.h
```

`solver/src/layer_events.h`, `solver/src/layer_births.h`, `solver/src/layer_children.h`, `solver/src/layer.h` (amended
by SSC.D275)

```cpp
// layer_events.h, layer_births.h, layer_children.h, layer.h: algorithm-complex-cases.ts
using partition_birth_ids = strong_value<struct partition_birth_ids_tag, std::vector<edge_id>>;
struct layer_births { std::vector<edge_id> outgoing; partition_birth_ids partitions; };
using child_group = strong_value<struct child_group_tag, std::vector<edge_id>>; // a ring, or node 8's component
step_result<std::vector<collision_event>> create_collisions(solver_state& state, std::span<edge_id const> members);
std::vector<collision_event> select_layer_window(std::span<collision_event const> events);
step_result<layer_births> bear_births(solver_state& state, layer_links& layer, std::span<edge_id const> members,
                                      std::span<std::vector<birth_token> const> borne);
std::vector<step_input> order_child_steps(std::span<child_group const> groups, std::span<edge_id const> outgoing,
                                          partition_birth_ids const& partitions); // orderChildren
std::vector<step_input> find_children_of_one_ring(solver_state const& state, layer_births const& births);
step_result<std::vector<step_input>> handle_layer(solver_state& state, step_input const& input,
                                                  std::span<wavefront_ring const> rings);
```

`solver/src/layer_resolution.h`, `solver/src/unaccepted_edges.h` (amended by SSC.D462)

```cpp
// layer_resolution.h: algorithm-complex-cases.ts resolveLayerEvents, resolvePairwise and resolveWhole
using layer_borne = std::vector<std::vector<birth_token>>;     // each event's births, in resolution order
using layer_merges = std::optional<std::vector<whole_merge>>;  // absent where the events are resolved pairwise
struct layer_resolution { std::vector<collision_event> events; layer_merges merges; };
step_result<layer_resolution> resolve_layer_events(solver_state const& state, std::span<wavefront_ring const> rings,
                                                   std::span<collision_event const> window);
step_result<layer_borne> resolve_pairwise(solver_state& state, layer_links& layer,
                                          std::span<collision_event const> events);
step_result<layer_borne> resolve_whole(solver_state& state, layer_links& layer,
                                       std::span<collision_event const> events, std::span<whole_merge const> merges);
// unaccepted_edges.h: the members not accepted, in the order given
std::vector<edge_id> find_unaccepted(solver_state const& state, std::span<edge_id const> members);
```

## 2. Decisions / Specification

### The links of a layer

54. **A pending birth is identified by its token**, linked in the act of its event, so two births with equal parents
    and source stay two.
55. **A gap's bisector takes the last arrival's clockwise parent and the first departure's widdershins parent**, and
    stands between the first departure's widdershins neighbour and the last arrival's clockwise neighbour. Worked, 4
    and 5 of the square as one run: parents clockwise 1 and widdershins 3, between 7 and 6.
56. **A pair collapse is that gap from the clockwise collider round to the widdershins one**, the widdershins collider
    being the one whose clockwise neighbour is the other, and fails where the two are not neighbours.
57. **A vertex-to-vertex event bears `{cw: cp(instigator), ws: wp(target)}` then `{cw: cp(target), ws:
    wp(instigator)}`**, both gaps read before either participant retires.
58. **A split bears `{cw: cp(instigator), ws: wall}` then `{cw: wall, ws: wp(instigator)}`**, the first standing from
    the piece's `from` to the instigator's clockwise neighbour and the second from its widdershins neighbour to the
    piece's end.
59. **Read, retire and link keep each writer's order**, which decides the links on a ring of two: collapse,
    vertex-to-vertex and split retire before they link, and a merge links every gap before it retires, the retire being `bear_whole_merge`'s, once after the bearing
    (amended by SSC.D393).
60. **A struck segment is read through this layer's successors and cuts**, one step of successor and never a walk, and
    a cut segment's piece is chosen by upstream's piece rule, by the striker's ring, which the caller gives (a split's
    is its instigator's), first and position along the wall last (amended by SSC.D275).
61. **A token leaves the pending births before it is replaced by its id**, so its writes to its own former self do
    nothing.
62. **Settling splices the unborn out in creation order, each reading the links the last left.**

### The generic layer

63. **A layer runs in upstream's phases, each a named call, and no event is resolved before the event set is final**:
    events, window, ladder if there is none (a function of its own), resolution, whole or narrowed (returning it with
    the final event set), every event resolved, births, children (given the input, final events and births), where
    node 8 adds its ring check, third fronts, refusal and children of several rings (amended by SSC.D275).
64. **A layer that cannot be whole is narrowed to its earliest moment and asked again**, and is pairwise only where
    that cannot be whole either. On a step of one ring, whole means every merge on it and no edge in two merges
    (amended by SSC.D275).
65. **Whole resolution takes every merge in order and then every split in edge-id order at its sited position**, and
    each merge terminates and accepts its unaccepted arrivals, if two or more, before it bears its gaps.
66. **An event whose instigator or target is accepted when it is resolved bears nothing and changes nothing.**
67. **Adjacency is asked again at resolution, from the links as stored then**, and never taken from the event's type.
68. **An event of two births or more partitions and of one collapses.** A ring of only pending births all at one node
    is never born.
69. **Partition births are ordered by the arc, then the clockwise parent**, the arc summing exterior gaps round the
    pending ring, and a later one of equal start and source is dropped only where the links allow it.
70. **The outgoing bisectors are the surviving members in input order, the partition births, then the collapse
    births**, and each is numbered as it is born.
71. **On a step of one ring, with no partition birth there is one child, of all the outgoing, whatever its rings.**
    Otherwise each ring among them is a child listing its members in outgoing order, ordered by its earliest partition
    birth, those with none last, then by its first member's place (amended by SSC.D275).

## 3. Deferred (explicitly out of scope)

- Merges across rings, third fronts, flat rings and components: node 8, through `whole_merge` and `handle_layer`.

## 4. Retirement

- None.
