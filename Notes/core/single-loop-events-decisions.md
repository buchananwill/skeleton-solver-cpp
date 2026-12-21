---
title: "Single-Loop Events: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-18
part_of: [single-loop-decisions.md]
---

# Single-Loop Events

This spec narrows node 7's [single-loop solver](./single-loop-decisions.md) ("node 7 n") to what happens inside a step
of one ring: the wavefront's links, the bisectors, the pricing and order of events, the generic layer and the two base
cases. It fixes declarations (§1) and behaviour (§2), without function bodies. The TypeScript at
`206b78d9c5604c3f42eea67ad9ea30da7d26be00` is the source of each body, and a decision here fixes what a port could get
wrong: a direction, a tie, an order, a signed zero or a state that is seen later. "Retirement n" is a decision of the
[retirement spec](./reference-retirement-decisions.md).

`cp(e)` and `wp(e)` are bisector `e`'s clockwise and widdershins parents, and in a brace `cw` and `ws` name those of a
bisector being born. The worked examples use two outlines in the space drawn. The **square** is (0, 0), (0, 2), (2, 2),
(2, 0), whose first bisectors are 4 to 7. The **L** is (0, 0), (0, 4), (2, 4), (2, 2), (4, 2), (4, 0), whose one reflex
vertex is 3, at (2, 2), with clockwise parent 3 and widdershins parent 2.

## 1. Type Roster

```text
solver/src/   wavefront_member.h, orbit.h, wavefront_links, arrival.h, arrivals, collision_event.h, collision,
              split_events, split_offset, split_validation, wall_queries, bisection, event_order, coincident_events, layer_links,
              vertex_event, whole_events, cross_ring_runs.h, third_fronts.h (amended by SSC.D275), terminal_ladder,
              terminal_cases, layer_events, layer_births, layer_children, layer, collision_handling: each {h,cpp}
              unless a header alone is named
```

All in `skeleton_solver::detail`. `[[nodiscard]]` is on every function that returns a value and is omitted here.
`solver_state`, `step_input`, `step_result` and `ring_direction` are node 7's §1.

`solver/src/wavefront_member.h`, and the three link structs that `solver_state` and the functions of
`wavefront_links.h` use, in `solver/src/wavefront_link_types.h`, which includes `wavefront_member.h` (amended by
SSC.D228 and SSC.D253)

```cpp
// wavefront_member.h: upstream's numbers in the link arrays: an id, a token below -1, or -1 as no value
using birth_token = strong_value<struct birth_token_tag, int>; // a layer's n-th pending birth, from 0
using wavefront_member = std::variant<edge_id, birth_token>;
using clockwise_link = strong_value<struct clockwise_link_tag, std::optional<wavefront_member>>;
using widdershins_link = strong_value<struct widdershins_link_tag, std::optional<wavefront_member>>;
using instigator_id = strong_value<struct instigator_id_tag, edge_id>;
using collision_target_id = strong_value<struct collision_target_id_tag, edge_id>; // a bisector or a struck wall
using segment_from_id = strong_value<struct segment_from_id_tag, edge_id>;
using segment_to_id = strong_value<struct segment_to_id_tag, edge_id>;
using last_arrival_id = strong_value<struct last_arrival_id_tag, edge_id>;
using first_departure_id = strong_value<struct first_departure_id_tag, edge_id>;
using widdershins_collider_id = strong_value<struct widdershins_collider_id_tag, edge_id>;
using clockwise_collider_id = strong_value<struct clockwise_collider_id_tag, edge_id>;
using wavefront_ring = strong_value<struct wavefront_ring_tag, std::vector<edge_id>>; // clockwise
struct wavefront_links { clockwise_link clockwise; widdershins_link widdershins; };
struct linked_segment { segment_from_id from; clockwise_link to; }; // a segment before it is known to be sound
struct collapse_sides { widdershins_collider_id widdershins; clockwise_collider_id clockwise; };
```

`solver/src/orbit.h`, `solver/src/arrival.h`, `solver/src/collision_event.h`, each from its comment

```cpp
// orbit.h: wavefront-links.ts orbit, read whole; the ids after start, ended before a repeat or an absent link
template <typename Next>
std::vector<wavefront_member> find_orbit(Next const& next, wavefront_member start);
using arrival_distance = strong_value<struct arrival_distance_tag, double>; // arrival.h
struct arrival { arrival_distance distance; edge_weight weight; }; // Arrival, less its budget
enum class collision_type // collision_event.h; in CollisionTypePriority's order
{
    interior_pair, interior_non_adjacent, interior_against_exterior, phantom_divergent_offset, out_of_bounds,
};
struct colliding_edges { instigator_id instigator; collision_target_id target; };
struct wavefront_segment { exterior_id wall; segment_from_id from; segment_to_id to; };
struct collision_event
{
    detail::arrival arrival;
    vector2 position;
    colliding_edges edges;
    intersection_kind intersection{};                              // intersectionData[2]
    collision_type type{};
    std::optional<wavefront_segment> struck_segment;               // a split's, kept when it is out of bounds
};
struct collision_memo { std::map<std::array<int, 2>, std::vector<collision_event>> events; }; // [instigator, target]
```

`solver/src/wavefront_links.h`, functions only (amended by SSC.D228)

```cpp
void link_initial_rings(solver_state& state, std::span<edge_id const> bisector_at_node);
void retire_bisectors(solver_state& state, std::span<edge_id const> ids);
bool are_neighbours(solver_state const& state, colliding_edges pair);
std::optional<collapse_sides> find_collapse_sides(solver_state const& state, colliding_edges pair);
bool is_face_closed(solver_state const& state, exterior_id wall);
bool is_refused_by_neighbours(solver_state const& state, instigator_id instigator, wavefront_segment segment);
std::vector<linked_segment> find_linked_segments(solver_state const& state, exterior_id wall);
std::vector<wavefront_ring> find_rings(solver_state const& state, std::span<edge_id const> ids); // ringsOfWavefront
std::vector<wavefront_ring> find_rings_among(solver_state const& state, std::span<edge_id const> ids);
```

`solver/src/arrivals.h`

```cpp
// arrivals.h: collision-helpers.ts
enum class arrival_order { earlier, same, later };                 // compareArrivals' -1, 0, 1
double get_time(arrival read);
double get_source_offset(graph const& solved, edge_id bisector);
arrival make_arrival(graph const& solved, edge_id bisector, ray_distance along); // arrivalOf, on its own ray
arrival make_birth_arrival(graph const& solved, edge_id bisector);
std::optional<arrival> find_node_birth_arrival(graph const& solved, node_id dated);
arrival get_later_arrival(arrival first, arrival second);
arrival_order compare_arrivals(arrival first, arrival second, simultaneity_window_length window);
bool do_arrivals_share_moment(arrival first, arrival second);
```

`solver/src/bisection.h`

```cpp
// bisection.h: algorithm-helpers.ts
struct bisection                                                   // BisectionParams
{
    clockwise_parent_id clockwise_parent;
    widdershins_parent_id widdershins_parent;
    node_id source;
};
void initialise_wavefront(solver_state& state);                    // initInteriorEdges
edge_id create_bisector(solver_state& state, bisection born);
step_result<edge_id> bear_bisector(solver_state& state, bisection born); // refuses an accepted parent
```

`solver/src/split_validation.h`, `split_events.h`, `split_offset.h`; `vertexAtOffset` is shared (amended by SSC.D275, D317)

```cpp
vector2 make_vertex_at_offset(graph const& solved, edge_id bisector, wall_basis wall, perpendicular_distance offset);
step_result<std::vector<wavefront_segment>> find_validating_segments(solver_state const& state,
    instigator_id instigator, exterior_id wall, arrival at);
step_result<std::optional<collision_event>> make_split_via_bisector(solver_state const& state, colliding_edges pair,
                                                                    ring_direction direction);
step_result<std::optional<collision_event>> make_split_from_wall(solver_state const& state, instigator_id instigator,
                                                                 exterior_id wall);
// split_offset.h: generate-split-event.ts, the two split offsets
struct split_offset { arrival at; vector2 position; intersection_kind kind; };       // SplitOffsetResult
std::optional<split_offset> find_offset_via_incenter(solver_state const& state, instigator_id instigator,
                                                     exterior_id wall);             // findOffsetViaIncenter
std::optional<split_offset> find_offset_by_direct_strike(solver_state const& state, instigator_id instigator,
                                                         exterior_id wall, ray_intersection forward);
```

`solver/src/wall_queries.h`

```cpp
wall_basis get_wall_basis(graph const& solved, exterior_id wall);
double compute_rate_against_wall(graph const& solved, edge_id bisector, exterior_id wall); // cross(d, e)
```

`solver/src/collision.h`

```cpp
step_result<std::vector<collision_event>> collide_interior_edges(solver_state const& state, colliding_edges pair);
step_result<std::vector<collision_event>> find_or_compute_collision(solver_state& state, colliding_edges pair);
collision_event price_head_on_pair(solver_state const& state, colliding_edges pair);
std::optional<collision_event> find_best_collision(std::span<collision_event const> events); // bestNonPhantomCollision
```

`solver/src/event_order.h`

```cpp
int compare_edge_ids(colliding_edges first, colliding_edges second);
std::vector<collision_event> find_earliest_moment(std::span<collision_event const> events);
std::vector<collision_event> order_pairwise_events(solver_state const& state, std::span<collision_event const> events);
```

`solver/src/coincident_events.h`

```cpp
using merge_position = strong_value<struct merge_position_tag, vector2>;
using merge_anchor = strong_value<struct merge_anchor_tag, vector2>;
struct coincident_merge { merge_position position; std::vector<edge_id> edges; merge_anchor anchor; };
step_result<std::vector<coincident_merge>> cluster_merges(std::span<collision_event const> events,
                                                          perceptual_floor_length floor);
std::vector<vector2> find_sited_positions(std::span<collision_event const> events, perceptual_floor_length floor);
bool do_merges_share_an_edge(std::span<coincident_merge const> merges);
```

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
`bear_whole_merge` bears the ring placement through `bear_merge` (amended by SSC.D275)

```cpp
using merge_arrivals = strong_value<struct merge_arrivals_tag, std::vector<edge_id>>; // vertex_event.h
struct ring_arrivals { wavefront_ring ring; merge_arrivals arrivals; };
using merge_run = strong_value<struct merge_run_tag, std::vector<edge_id>>; // contiguous, in its ring's clockwise order
std::vector<merge_run> find_contiguous_runs(wavefront_ring const& ring, std::span<edge_id const> members);
std::vector<merge_gap> make_merge_gaps(graph const& solved, std::span<merge_run const> runs);    // mergeGaps
std::vector<birth_token> bear_gaps(solver_state& state, layer_links& layer, std::span<merge_gap const> gaps,
                                   node_id source);                                             // bearGaps
std::vector<birth_token> bear_merge(solver_state& state, layer_links& layer, ring_arrivals const& met, node_id source);
using cross_ring_runs = std::array<merge_run, 2>;                      // cross_ring_runs.h; two rings' runs
using merge_placement = std::variant<wavefront_ring, cross_ring_runs>; // node 7 places every merge on one ring
using facing_gap = strong_value<struct facing_gap_tag, int>;           // third_fronts.h; an index into the gaps
struct third_front_cut { std::vector<merge_gap> gaps; facing_gap facing; wavefront_segment segment; };
struct third_front { std::vector<collision_event> splits; std::optional<third_front_cut> cut; }; // no cut: refused
struct merge_termination { merge_arrivals arrivals; node_id node; }; // whole_events.h
struct whole_merge { coincident_merge merge; merge_placement placement; std::optional<third_front> meeting; };
step_result<std::optional<std::vector<whole_merge>>> find_whole_events(solver_state const& state,
    std::span<wavefront_ring const> rings, std::span<collision_event const> events);
std::vector<birth_token> bear_whole_merge(solver_state& state, layer_links& layer, whole_merge const& whole,
                                          merge_termination const& at); // the layer's only bearing of a whole merge
step_result<std::vector<birth_token>> handle_collision_event(solver_state& state, layer_links& layer,
                                                             collision_event event); // collision_handling.h
```

`solver/src/terminal_ladder.h`, `solver/src/terminal_cases.h`, each from its comment

```cpp
using closure_position = strong_value<struct closure_position_tag, vector2>;
using terminal_rung = std::variant<closure_position, colliding_edges>; // a closure, or the completion's pair
std::vector<exterior_id> find_distinct_parents(graph const& solved, std::span<edge_id const> ids);
std::optional<closure_position> find_degenerate_closure(solver_state const& state, std::span<edge_id const> ids);
std::optional<terminal_rung> climb_terminal_ladder(solver_state& state, std::span<edge_id const> ids);
std::optional<step_failure_kind> apply_closure(solver_state& state, std::span<edge_id const> ids, closure_position at);
std::optional<step_failure_kind> handle_pair(solver_state& state, std::array<edge_id, 2> pair); // terminal_cases.h
std::optional<step_failure_kind> handle_triangle(solver_state& state, std::array<edge_id, 3> triangle);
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

## 2. Decisions / Specification

### The wavefront's links

1. **The links are the one source of wavefront order**: no neighbour, ring, segment or side is found by a shared parent
   or by arithmetic on ids.
2. **A live bisector's clockwise parent is its clockwise neighbour's widdershins parent**, which is the direction of
   every link. Worked, on the square: bisector 4 has parents clockwise 0 and widdershins 3, clockwise neighbour 5 and
   widdershins neighbour 7 *(measured)*, and 5's widdershins parent is 0.
3. **A slot holds an id, a token or nothing**, the first rings wrap within their own loop, and retiring a bisector
   empties both its slots.
4. **A token that a failed layer left is read as upstream reads its number**: it ends a ring's orbit, is never live and
   so breaks a segment, equals no id, and to a later layer means that layer's birth of the same index, as each layer
   numbers from zero.
5. **An orbit ends before an id it has given, the start included, or at an absent link**. Every walk of links is an
   orbit except the walk of cuts in a struck segment, whose bound is upstream's 64 hops and no function of the input.
6. **Rings are found from each given id in order, a ring stopping at a member already placed**. The rings among a set
   are those rings with every other member left out.
7. **A segment of a wall is each live bisector whose clockwise parent is the wall, in ascending id, with its clockwise
   link**. Its soundness is judged before it becomes a `wavefront_segment`.
8. **The neighbour guard refuses a segment whose `from` is the instigator or its clockwise neighbour, or whose `to` is
   the instigator or its widdershins neighbour.**

### Bisectors

9. **A birth with an accepted parent fails before it changes anything.**
10. **A bisector's basis is the weighted bisected basis of the clockwise parent's basis and the negated widdershins
    one**, each parent's own weight passed as that parent's, and, unless its rate reads as zero, is negated where that
    rate `cross(basis, clockwise parent's basis)` is below zero. Worked, on the L's vertex 3 at unit weights: the sum is
    (1, 1), the rate -0.707, so the basis is (-0.707, -0.707), into the L. The square's vertex 0 has rate +0.707 and
    keeps (0.707, 0.707).
11. **A zero rate leaves the sign to the parents' order**: where the basis and the clockwise parent's are within
    `zero_rate_sine_bar`, the basis is negated only if `cross(clockwise, widdershins) < 0` and those raw parents are not
    within the angular resolution.
12. **A bisector is reflex where the dot of its clockwise parent's basis and its own is below zero**, weights or none,
    which is upstream's defect on weighted input and is reproduced. Worked: -0.707 for the L's vertex 3, so reflex, and
    +0.707 for the square's vertex 0.
13. **A birth scans every wall but its two parents, in id order, to bound its life**: a wall counts where both
    distances are positive against its ray from its source node and again against its ray from its target node with
    the basis negated, so a NaN skips it (DIFF-27). The time kept is of the first intersection's travel.
14. **`max_offset` ignores a time below zero, else keeps the `minimum`**, so either zero and NaN can be stored, and none
    of the three, being falsy, clamps an event (DIFF-28). A NaN is a known defect against scope 47, kept from upstream
    to node 12 (SSC.D10): no refusal, and an issue note once the invariant rows show one (amended by SSC.D290).
15. **The first bisectors are born in exterior id order**, each with its own node's edge as clockwise parent and the
    loop's previous edge as widdershins parent.

### Arrivals

16. **An arrival is a pair of distance and the clockwise parent's weight**, and is divided only for the time a bound
    stores and the local time a split's validation walks.
17. **A bisector's source offset is zero when it is primary, and otherwise the cross of the unit separation from the
    parent's source with the parent's basis, times the root-of-squares length.**
18. **An arrival's distance is the source offset plus the travel times the rate, with zero in place of that product
    where `is_offset_rate_zero`**. The addition is always made, so a zero source plus a -0 travel is +0.
19. **Two arrivals compare by `d1 * w2 - d2 * w1`**: `same` if it is exactly zero or its magnitude is strictly below
    `window * minimum(w1, w2)`, `earlier` if below zero, else `later`, a NaN being `later`. Worked: (1, 1) against
    (3, 2) gives -1, so earlier, as times 1 and 1.5 are.
20. **A sort by arrival is at window zero and precedes only on `earlier`**, so exact ties keep the given order.
21. **The later arrival is the first on `d1 * w2 >= d2 * w1`**, and so the second where that is NaN.
22. **The windows of the layer, the phantom test, the snap, the closures and the not-yet-born test are all
    `held_simultaneity_window`**, never the floor's simultaneity window.

### Pricing a pair

23. **A pair has no event where its kind is diverging, parallel, identical source or co-linear from the second**, or
    head-on with rates that cancel within `compute_weighted_rate_sum_rounding_bound`.
24. **A head-on meeting splits the separation where the two times agree**, the numerator being
    `sB * wA - sA * wB + separation * rateB * wA` and the second travel the separation less the first.
25. **A pair's event is phantom where its two arrivals differ or the first's distance is at most zero**, and otherwise
    is adjacent or not by the stored links alone.
26. **A pair's event carries the later arrival and the point along the instigator's ray.**
27. **Where the instigator is primary and reflex the two splits via the other bisector precede the pair's own event**,
    the widdershins one first. The widdershins one strikes that bisector's clockwise parent and the clockwise one its
    widdershins parent.
28. **An event past the instigator's bound becomes `out_of_bounds` and keeps every other field**, by comparison at
    window zero with the bound times the clockwise parent's weight.

### The memo

29. **The memo is observable and is upstream's exactly** (retirement 13): keyed by instigator and target in
    call order, it keeps the events with the types priced then, so an event can stay non-adjacent after its two became
    neighbours and take that priority.
30. **A reflex instigator is never memoised**, as its splits change with the segments, and acceptance of either edge is
    asked afresh ahead of every lookup.
31. **An empty answer is memoised and a failure is not.**

### Splits

32. **A split cannot strike from behind**: `cross(instigator's basis, wall's basis) > 0` refuses it. Worked: the L's
    vertex 3 against wall 5, basis (-1, 0), gives -0.707 and may strike.
33. **The two forms keep their two spellings of the rate towards the wall**, `-cross(d, e)` for the incenter and
    `cross(-d, e)` for the direct strike, which differ in the sign of an exact zero.
34. **Both forms refuse a divisor within `compute_weighted_rate_sum_rounding_bound`.**
35. **The incenter form travels `(E0 * wcw - D0 * we) / divisor` and is discarded where its distance is below zero**,
    `E0` being the source's inward distance from the wall and `D0` from the clockwise parent. Worked, the L's vertex 3
    against wall 5: `(2 * 1 - 0 * 1) / 1.414` is 1.414, the point (1, 1) at distance 1.
36. **The direct strike travels `length1 * q * wcw / divisor` and its distance is that times the parent's rate, with
    no addition and no discard of a negative**, `q` being the rate towards the wall. Its length is of the forward
    ray's intersection even where only the reversed ray reached the line.
37. **The line is reached on a converging kind, or on a positive instigator travel with the wall's magnitude strictly
    below the lane**, forward ray or reversed.
38. **A direct strike takes the first validating segment without the neighbour guard, and the incenter the first the
    guard does not refuse.** The two entries differ in their other guards: asked through another bisector, an accepted
    wall or instigator parent is no event and the incenter is the only form, while asked of the wall itself the
    secondary rank is no event and an accepted one of those three a failure, both only after the direct strike found
    none.
39. **Every segment of the wall is judged sound before any is filtered to the step's members**, so a broken link of
    another input fails this one. The validating segments stay in ascending `from`.
40. **A segment validates where neither end is yet to be born and both end rays converge with the instigator's**: the
    `to` end's ray runs against the wall's basis and the `from` end's along it, each end placed by the local time times
    the struck wall's weight.
41. **A split keeps the kind of the instigator against the wall's forward ray**, because the pair's handler can take a
    split as its best event and branch on that kind.

### The order of events

42. **A layer's events are gathered instigator by instigator in the input's order**: against every member, itself
    included, then, for a primary reflex one, against every exterior parent of the input with its duplicates. Phantom
    and out-of-bounds events are then dropped.
43. **The exterior parents are each member's clockwise parent, then the first member's widdershins parent.**
44. **The layer is a prefix of the events sorted by arrival**, cut at the first later than the best by the held window,
    the best replaced only by an exactly earlier one, and never a filter of the whole list.
45. **A moment is a single-linkage run of the sorted events at 64 ulps of the larger product**, with `<=`, so equal
    arrivals are one moment.
46. **The pairwise order is moment, priority, place, then edge ids**, instigator before target, and priority is
    `collision_type`'s declaration order.
47. **Within a moment an event nearer along a shared bisector goes first where the difference is strictly over the
    floor**, the first unblocked of the given order being placed, and the first unplaced on a cycle (DIFF-54).
48. **The distance along a ray is the dot with the basis over its `compute_hypotenuse`.**
49. **A place is a column by linkage on x and a cell within it by linkage on y**, each sorted by `key(a) - key(b) < 0`
    and linked on `!(next - previous > floor)`, ordered left, then low.

### Coincidence

50. **Merges cluster interior events alone, visited by exact arrival, edge ids, then position**, each joining the
    nearest anchor strictly within the floor by `compute_hypotenuse`, the earlier anchor on a tie, or founding one.
51. **A cluster's position is the member nearest the centroid by squares, a tie going to the lesser x, then y**, and
    its edges ascend. Merges are ordered by their least edge.
52. **A merge outside the floor of its anchor, or two anchors within it, is `unanchored_merge`**, which a NaN position
    reaches.
53. **Split siting uses every split of the layer, those a merge has voided included**, and leaves a cluster untouched
    where every member is the same point as the representative in the arithmetic box.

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
    vertex-to-vertex and split retire before they link, and a merge links every gap before it retires.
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

### The pair and the triangle

72. **The pair first snaps each bisector in order, then tries the one left again**: the nearest node but its source, at
    a positive root-of-squares distance on the ray by `point_on_ray_sine_bar`, not before the birth, and at the node's
    own arrival where it has one. The first of equal distances wins.
73. **The pair then takes, in order**: cross-wiring on head-on, the shared source on identical source, collisions, the
    degenerate closure, the reversed ordering, the ladder, failure. A snap made before any of them stays.
74. **The pair's best event that is co-linear from the first closes on the leading source**, the second's where
    `dot(source2 - source1, basis1) > 0`, else the first's. Any other best terminates both at its point.
75. **The best event is the first by arrival of those neither phantom nor out of bounds, else of all.**
76. **The triangle is first the three-line solve**, with rows (inward normal, minus the weight) over exactly three
    distinct parents in first-seen order, refused where the determinant is within its rounding bound or the offset is
    negative beyond its own. It then tries the pairings (0,1), (1,2), (2,0), (1,0), (2,1), (0,2), then the ladder.
77. **The ladder is degenerate closure, parallel closure, coaxial completion, in that order for all three handlers.**
78. **A degenerate closure is the first anchor that every other ray reaches forward within the lane, none before its
    own birth and all arriving in one window of the first**, an edge already at the anchor arriving at its birth.
79. **A parallel closure needs parents and bases each pairwise parallel at the resolution and no opposed head-on
    pair**, and its anchor is the lowest id that every other reaches forward.
80. **A coaxial completion is, of the antiparallel pairs that point together, the first of least symmetric lateral
    offset**, and its diagnostic is pushed before anything is priced and stays if the step then fails.
81. **The pair cross-wires a completion and prices nothing, while the triangle and the layer price it head-on**, at the
    midpoint where the rates cancel and never as phantom: the triangle terminates all three at that point and the layer
    takes it as its one event.
82. **A closure terminates only edges without a target, culls every edge now at its own source, then accepts and
    retires all.**

### Over node 5

83. **Node 5's projection parameters take upstream's operands in upstream's positions**, which their types name:
    `project_to_perpendicular` takes the unit separation first and the wall's basis second, and
    `project_from_perpendicular` the bisector's basis first and the wall's second. Worked: bisector (0.707, 0.707) and
    wall (0, 1) give a cross of +0.707, and exchanged they give -0.707.

## 3. Deferred (explicitly out of scope)

- Merges across rings, third fronts, flat rings and components: node 8, through `whole_merge` and `handle_layer`.
- Consolidating node 6's `is_degenerate_ring` (`<`) with node 8's ring test (`!(>)`), or node 7 38's antiparallel test
  with `wallsAreAntiparallel`: never, as each pair's results differ at the bar and on NaN (amended by SSC.D275).
- Upstream's measured alternatives to a held window, bar or rule: after parity (scope 25, 49).

## 4. Retirement

- None.
