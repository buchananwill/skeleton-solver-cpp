#include "collision_event.h"
#include "default_floor.h"
#include "layer_births.h"
#include "ring_children.h"
#include "same_bits.h"
#include "solve_stages_birth_states.h"
#include "solve_stages_checks.h"
#include "solve_stages_flat_ring_states.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

// Node 8 22 and 23, on hand-built rings. A corner ring's parent is wall 0, whose source (0, 3) is an inner ring's
// witness; bisector ids start at 5 on the walls of the base flat ring, and at 8 on the holed boundary.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::layer_births;
using skeleton_solver::detail::partition_birth_ids;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::wavefront_ring;

using corner_list = std::vector<vector2>;

struct layer_time_row
{
    std::string name;
    std::vector<hand_event> events;
    double expected{};
};

// A state, what its step took, and what its layer left.
struct several_ring_layer
{
    solver_state state;
    step_input input;
    std::vector<collision_event> events;
    layer_births births;
};

// A member on a node of its own at `from`, which travels along `basis`.
struct travelling_member
{
    vector2 from;
    clockwise_parent_number wall;
    vector2 basis;
};

// Rings beside the base flat ring, whose ids start at 8, and what the components refuse of them.
struct component_failure_row
{
    std::string name;
    std::vector<corner_list> rings;
    std::vector<int> outgoing;
    std::vector<int> live;
    step_failure_kind expected{};
};

[[nodiscard]] std::vector<layer_time_row> make_layer_time_rows();
[[nodiscard]] std::vector<component_failure_row> make_component_failure_rows();
void check_layer_time(layer_time_row const& row);
void check_component_failure(component_failure_row const& row);

void check_older_ring_reads_the_layer_time();
void check_older_members_stand_at_their_vertices();
void check_members_outside_the_step_are_newborn();
void check_rings_read_among_outgoing();
void check_flat_ring_closed_and_others_go_on();
void check_only_a_flat_ring_leaves_no_child();
void check_no_outgoing_leaves_no_child();
void check_group_lists_outer_and_inner_in_outgoing_order();
void check_ordered_by_claim_with_a_closed_partition_birth();
void check_ordered_by_first_member_without_a_claim();
void check_ring_of_two_is_its_own_child();
void check_no_final_event_closes_nothing();
void check_flat_segment_against_wall_closes_nothing();
void check_accepted_parent_from_a_ridge();

[[nodiscard]] corner_list make_clockwise_corners(vector2 low, vector2 high);
[[nodiscard]] corner_list make_widdershins_corners(vector2 low, vector2 high);
[[nodiscard]] solver_state make_wall_state();
wavefront_ring add_base_ring(solver_state& state);
wavefront_ring add_linked_corners(solver_state& state, corner_list const& corners);
wavefront_ring add_travelling_ring(solver_state& state, std::vector<travelling_member> const& members);
[[nodiscard]] layer_births make_hand_births(std::vector<int> const& outgoing, std::vector<int> const& partitions);
[[nodiscard]] std::vector<collision_event> make_events_at(std::vector<double> const& times);
// A layer of every outgoing bisector newborn, at time 1.
[[nodiscard]] several_ring_layer make_newborn_layer(solver_state state, layer_births births);
// A layer on the holed boundary whose step took all of `outgoing`.
[[nodiscard]] several_ring_layer make_older_layer(solver_state state, std::vector<int> const& outgoing,
                                                  std::vector<double> const& times);
[[nodiscard]] step_result<std::vector<step_input>> find_layer_result(several_ring_layer& layer);
void expect_layer_children(several_ring_layer& layer, id_lists const& expected);

void add_ring_children_rows()
{
    for (layer_time_row const& row : make_layer_time_rows())
    {
        add_test("skeleton.solve_stages.ring_children.time." + row.name, [row] { check_layer_time(row); });
    }
    std::string const children = "skeleton.solve_stages.ring_children.children.";
    add_test(children + "older_ring_reads_the_layer_time", check_older_ring_reads_the_layer_time);
    add_test(children + "older_members_stand_at_their_vertices", check_older_members_stand_at_their_vertices);
    add_test(children + "members_outside_the_step_are_newborn", check_members_outside_the_step_are_newborn);
    add_test(children + "rings_read_among_outgoing", check_rings_read_among_outgoing);
    add_test(children + "flat_ring_closed_and_others_go_on", check_flat_ring_closed_and_others_go_on);
    add_test(children + "only_a_flat_ring_leaves_no_child", check_only_a_flat_ring_leaves_no_child);
    add_test(children + "no_outgoing_leaves_no_child", check_no_outgoing_leaves_no_child);
    add_test(children + "group_lists_outer_and_inner_in_outgoing_order",
             check_group_lists_outer_and_inner_in_outgoing_order);
    add_test(children + "ordered_by_claim_with_a_closed_partition_birth",
             check_ordered_by_claim_with_a_closed_partition_birth);
    add_test(children + "ordered_by_first_member_without_a_claim", check_ordered_by_first_member_without_a_claim);
    add_test(children + "ring_of_two_is_its_own_child", check_ring_of_two_is_its_own_child);
    std::string const failure = "skeleton.solve_stages.ring_children.failure.";
    add_test(failure + "no_final_event_closes_nothing", check_no_final_event_closes_nothing);
    add_test(failure + "flat_segment_against_wall_closes_nothing", check_flat_segment_against_wall_closes_nothing);
    add_test(failure + "accepted_parent_from_a_ridge", check_accepted_parent_from_a_ridge);
    for (component_failure_row const& row : make_component_failure_rows())
    {
        add_test(failure + row.name, [row] { check_component_failure(row); });
    }
}

// The tied pair cross-multiplies to one product, 3.0000000000000018, and divides to two different times.
std::vector<layer_time_row> make_layer_time_rows()
{
    hand_event const tied_first{.distance = hand_distance{1}, .weight = hand_weight{3}};
    hand_event const tied_second{.distance = hand_distance{1.0000000000000007},
                                 .weight = hand_weight{3.0000000000000018}};
    hand_event const at_one{.distance = hand_distance{1}};
    hand_event const at_nan{.distance = hand_distance{not_a_number}};
    return {
        {.name = "earliest_by_moment",
         .events = {{.distance = hand_distance{3}},
                    {.distance = hand_distance{3}, .weight = hand_weight{3}},
                    {.distance = hand_distance{2}}},
         .expected = 1},
        {.name = "one_event", .events = {{.distance = hand_distance{5}, .weight = hand_weight{2}}}, .expected = 2.5},
        {.name = "tie_keeps_the_first", .events = {tied_first, tied_second}, .expected = 0.3333333333333333},
        {.name = "tie_keeps_the_first_exchanged", .events = {tied_second, tied_first}, .expected = 0.33333333333333337},
        {.name = "first_arrival_stays_nan", .events = {at_nan, at_one}, .expected = not_a_number},
        {.name = "later_arrival_never_replaces_nan", .events = {at_one, at_nan}, .expected = 1},
    };
}

std::vector<component_failure_row> make_component_failure_rows()
{
    std::vector<int> const one_ring{8, 9, 10, 11};
    std::vector<int> const two_rings{8, 9, 10, 11, 12, 13, 14, 15};
    std::vector<int> const base_and_two_rings{5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
    corner_list const inner = make_widdershins_corners(point(200, 200), point(201, 201));
    return {
        // The lobes are unequal, so its area of -4 makes it no flat candidate, as a ring of no area would be.
        {.name = "ring_crosses_itself",
         .rings = {{point(0, 0), point(4, 4), point(4, 0), point(0, 2)}},
         .outgoing = {5, 6, 7, 8, 9, 10, 11},
         .live = one_ring,
         .expected = step_failure_kind::ring_crosses_itself},
        // Only a ring of one or two reaches the components degenerate, and a ring of two is unclassified.
        {.name = "ring_without_area",
         .rings = {make_clockwise_corners(point(100, 100), point(110, 110))},
         .outgoing = {5, 6, 7, 8},
         .live = one_ring,
         .expected = step_failure_kind::ring_without_area},
        // The witness lies on the outer ring's left edge.
        {.name = "witness_beside_outer_ring",
         .rings = {make_clockwise_corners(point(0, -10), point(50, 50)), inner},
         .outgoing = base_and_two_rings,
         .live = two_rings,
         .expected = step_failure_kind::witness_beside_outer_ring},
        {.name = "witness_in_no_outer_ring",
         .rings = {make_clockwise_corners(point(100, 100), point(110, 110)), inner},
         .outgoing = base_and_two_rings,
         .live = two_rings,
         .expected = step_failure_kind::witness_in_no_outer_ring},
    };
}

void check_layer_time(layer_time_row const& row)
{
    std::vector<collision_event> const events = make_hand_events(row.events);
    EXPECT_TRUE(have_same_number("layer time", "expected", skeleton_solver::detail::find_layer_time(events).value,
                                 row.expected));
}

// Node 8 7's last row: the flat ring is closed before the components refuse, and the other rings stay as they were.
void check_component_failure(component_failure_row const& row)
{
    solver_state state = make_wall_state();
    add_base_ring(state);
    for (corner_list const& corners : row.rings)
    {
        add_linked_corners(state, corners);
    }
    several_ring_layer layer = make_newborn_layer(std::move(state), make_hand_births(row.outgoing, {}));
    expect_failure(find_layer_result(layer), row.expected);
    expect_retired(layer.state, {5, 6, 7});
    expect_live(layer.state, row.live);
}

// At time 2, A (2, 1), B (2, 5) and C (4, 4) have area -4, so the ring is outer. At time 6, listed first, A (6, 1),
// B (6, 5) and C (4, 0) have area 4, and an inner ring's witness would lie in no outer ring.
void check_older_ring_reads_the_layer_time()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    add_travelling_ring(state, {{.from = point(1, 1), .wall = clockwise_parent_number{0}, .basis = make_east()},
                                {.from = point(1, 5), .wall = clockwise_parent_number{0}, .basis = make_east()},
                                {.from = point(4, 5), .wall = clockwise_parent_number{1}, .basis = make_south()}});
    several_ring_layer layer = make_older_layer(std::move(state), {8, 9, 10}, {6, 2});
    expect_layer_children(layer, {{8, 9, 10}});
}

// The sources all lie on x = 1, which as newborn would make a degenerate ring that is no flat termination. At time 3
// A (3, 1), C (1, 3) and B (3, 5) have area -4.
void check_older_members_stand_at_their_vertices()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    add_travelling_ring(state, {{.from = point(1, 1), .wall = clockwise_parent_number{0}, .basis = make_east()},
                                {.from = point(1, 4), .wall = clockwise_parent_number{1}, .basis = make_south()},
                                {.from = point(1, 5), .wall = clockwise_parent_number{0}, .basis = make_east()}});
    several_ring_layer layer = make_older_layer(std::move(state), {8, 9, 10}, {3});
    expect_layer_children(layer, {{8, 9, 10}});
}

// Read as older, every member would stand on x = 4 at time 4, a degenerate ring that is no flat termination.
void check_members_outside_the_step_are_newborn()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    add_travelling_ring(state, {{.from = point(1, 1), .wall = clockwise_parent_number{0}, .basis = make_east()},
                                {.from = point(1, 5), .wall = clockwise_parent_number{0}, .basis = make_east()},
                                {.from = point(3, 5), .wall = clockwise_parent_number{0}, .basis = make_east()},
                                {.from = point(3, 1), .wall = clockwise_parent_number{0}, .basis = make_east()}});
    several_ring_layer layer{.state = std::move(state),
                             .input = step_input{.members = {}},
                             .events = make_events_at({4}),
                             .births = make_hand_births({8, 9, 10, 11}, {})};
    expect_layer_children(layer, {{8, 9, 10, 11}});
}

// Member 8 is linked in the ring and is not outgoing, and the three that are still have area.
void check_rings_read_among_outgoing()
{
    solver_state state = make_wall_state();
    add_linked_corners(state, make_clockwise_corners(point(-20, -20), point(40, 40)));
    several_ring_layer layer = make_newborn_layer(std::move(state), make_hand_births({5, 6, 7}, {}));
    expect_layer_children(layer, {{5, 6, 7}});
}

// The flat ring's fronts stand on y = 2 only at time 1, so the later event, listed first, would refuse it. Its members
// are listed among the other ring's.
void check_flat_ring_closed_and_others_go_on()
{
    solver_state state = make_wall_state();
    add_base_ring(state);
    add_linked_corners(state, make_clockwise_corners(point(-20, -20), point(40, 40)));
    several_ring_layer layer{.state = std::move(state),
                             .input = step_input{.members = {}},
                             .events = make_events_at({7, 1}),
                             .births = make_hand_births({5, 6, 8, 9, 10, 11, 7}, {})};
    expect_layer_children(layer, {{8, 9, 10, 11}});
    expect_retired(layer.state, {5, 6, 7});
    expect_live(layer.state, {8, 9, 10, 11});
}

void check_only_a_flat_ring_leaves_no_child()
{
    solver_state state = make_wall_state();
    add_base_ring(state);
    several_ring_layer layer = make_newborn_layer(std::move(state), make_hand_births({5, 6, 7}, {}));
    expect_layer_children(layer, {});
    expect_retired(layer.state, {5, 6, 7});
}

void check_no_outgoing_leaves_no_child()
{
    several_ring_layer layer = make_newborn_layer(make_wall_state(), make_hand_births({}, {}));
    expect_layer_children(layer, {});
}

// The rings trace as {11, 12, 9, 10} and {6, 7, 8, 5}, and the one child lists them in outgoing order.
void check_group_lists_outer_and_inner_in_outgoing_order()
{
    solver_state state = make_wall_state();
    add_linked_corners(state, make_clockwise_corners(point(-20, -20), point(40, 40)));
    add_linked_corners(state, make_widdershins_corners(point(2, 4), point(3, 5)));
    several_ring_layer layer = make_newborn_layer(std::move(state), make_hand_births({11, 6, 9, 8, 5, 12, 7, 10}, {}));
    expect_layer_children(layer, {{11, 6, 9, 8, 5, 12, 7, 10}});
}

// The closed ring's birth 5 keeps its place in the claims, and 13 claims before 9, against the order of the rings.
void check_ordered_by_claim_with_a_closed_partition_birth()
{
    solver_state state = make_wall_state();
    add_base_ring(state);
    add_linked_corners(state, make_clockwise_corners(point(-20, -20), point(3, 40)));
    add_linked_corners(state, make_clockwise_corners(point(4, -20), point(40, 40)));
    several_ring_layer layer =
        make_newborn_layer(std::move(state), make_hand_births({5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, {5, 13, 9}));
    expect_layer_children(layer, {{12, 13, 14, 15}, {8, 9, 10, 11}});
}

// The components found the order far, near; the inner ring's members come first in the list and join the near ring.
void check_ordered_by_first_member_without_a_claim()
{
    solver_state state = make_wall_state();
    add_linked_corners(state, make_widdershins_corners(point(200, 200), point(201, 201)));
    add_linked_corners(state, make_clockwise_corners(point(20, 20), point(30, 30)));
    add_linked_corners(state, make_clockwise_corners(point(-5, -5), point(5, 10)));
    several_ring_layer layer =
        make_newborn_layer(std::move(state), make_hand_births({5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}, {}));
    expect_layer_children(layer, {{5, 6, 7, 8, 13, 14, 15, 16}, {9, 10, 11, 12}});
}

void check_ring_of_two_is_its_own_child()
{
    solver_state state = make_wall_state();
    add_linked_corners(state, {point(30, 30), point(31, 31)});
    add_linked_corners(state, make_clockwise_corners(point(-20, -20), point(40, 40)));
    several_ring_layer layer = make_newborn_layer(std::move(state), make_hand_births({5, 6, 7, 8, 9, 10}, {}));
    expect_layer_children(layer, {{5, 6}, {7, 8, 9, 10}});
}

// SSC.D569, its state planted by hand: births borne and settled, and a flat ring that any later phase would close.
// Whether a real holed input reaches this is unmeasured.
void check_no_final_event_closes_nothing()
{
    solver_state state = make_wall_state();
    add_base_ring(state);
    add_linked_corners(state, make_clockwise_corners(point(-20, -20), point(40, 40)));
    solver_state const before = state;
    several_ring_layer layer{.state = std::move(state),
                             .input = step_input{.members = {}},
                             .events = {},
                             .births = make_hand_births({5, 6, 7, 8, 9, 10, 11}, {})};
    expect_failure(find_layer_result(layer), step_failure_kind::no_final_event);
    expect_same_graph_and_acceptance(layer.state, before);
    expect_live(layer.state, {5, 6, 7, 8, 9, 10, 11});
    EXPECT_TRUE(layer.state.diagnostics.empty());
}

// The base ring passes and the ring with a and b swapped fails, so the base ring is not closed either.
void check_flat_segment_against_wall_closes_nothing()
{
    solver_state state = make_wall_state();
    add_base_ring(state);
    wavefront_ring const swapped = add_base_members(state, {point(8, 2), point(5, 2), point(2, 2)});
    link_ring(state, list_ids(swapped.value));
    solver_state const before = state;
    several_ring_layer layer = make_newborn_layer(std::move(state), make_hand_births({5, 6, 7, 8, 9, 10}, {}));
    expect_failure(find_layer_result(layer), step_failure_kind::flat_segment_against_wall);
    expect_same_graph_and_acceptance(layer.state, before);
    expect_live(layer.state, {5, 6, 7, 8, 9, 10});
}

// The ridge's wall is accepted, so its birth fails after the ring's members have ended: no ridge, and no retiring.
void check_accepted_parent_from_a_ridge()
{
    flat_scene scene = make_ridge_scene();
    link_ring(scene.state, list_ids(scene.ring.value));
    accept_hand_edge(scene.state, edge_id{0});
    several_ring_layer layer = make_newborn_layer(std::move(scene.state), make_hand_births({4, 5, 6, 7}, {}));
    expect_failure(find_layer_result(layer), step_failure_kind::accepted_parent);
    EXPECT_EQ(layer.state.graph.edges.size(), 8U) << "no ridge is born";
    expect_live(layer.state, {4, 5, 6, 7});
}

corner_list make_clockwise_corners(vector2 low, vector2 high)
{
    return {low, point(low.x, high.y), high, point(high.x, low.y)};
}

corner_list make_widdershins_corners(vector2 low, vector2 high)
{
    return {low, point(high.x, low.y), high, point(low.x, high.y)};
}

solver_state make_wall_state()
{
    return make_flat_state(make_base_walls(), make_flat_tolerances(default_floor));
}

// The base flat ring, of ids 5, 6 and 7, on y = 2.
wavefront_ring add_base_ring(solver_state& state)
{
    wavefront_ring ring = add_base_members(state, {point(2, 2), point(5, 2), point(8, 2)});
    link_ring(state, list_ids(ring.value));
    return ring;
}

wavefront_ring add_linked_corners(solver_state& state, corner_list const& corners)
{
    std::vector<walk_step> walk;
    std::ranges::transform(corners, std::back_inserter(walk), [](vector2 corner) {
        return walk_step{.at = corner, .clockwise = clockwise_parent_number{base_t1}};
    });
    wavefront_ring ring = add_walk(state, walk);
    link_ring(state, list_ids(ring.value));
    return ring;
}

wavefront_ring add_travelling_ring(solver_state& state, std::vector<travelling_member> const& members)
{
    wavefront_ring ring;
    for (travelling_member const& member : members)
    {
        edge_id const wall{member.wall.value};
        ring.value.push_back(
            add_hand_bisector(state, hand_bisector{.source = add_hand_node(state.graph, member.from),
                                                   .clockwise_parent = skeleton_solver::clockwise_parent_id{wall},
                                                   .widdershins_parent = skeleton_solver::widdershins_parent_id{wall},
                                                   .basis = member.basis}));
    }
    link_ring(state, list_ids(ring.value));
    return ring;
}

layer_births make_hand_births(std::vector<int> const& outgoing, std::vector<int> const& partitions)
{
    return layer_births{.outgoing = make_edge_ids(outgoing),
                        .partitions = partition_birth_ids{make_edge_ids(partitions)}};
}

std::vector<collision_event> make_events_at(std::vector<double> const& times)
{
    std::vector<hand_event> described;
    std::ranges::transform(times, std::back_inserter(described),
                           [](double time) { return hand_event{.distance = hand_distance{time}}; });
    return make_hand_events(described);
}

several_ring_layer make_newborn_layer(solver_state state, layer_births births)
{
    return several_ring_layer{.state = std::move(state),
                              .input = step_input{.members = {}},
                              .events = make_events_at({1}),
                              .births = std::move(births)};
}

several_ring_layer make_older_layer(solver_state state, std::vector<int> const& outgoing,
                                    std::vector<double> const& times)
{
    return several_ring_layer{.state = std::move(state),
                              .input = step_input{.members = make_edge_ids(outgoing)},
                              .events = make_events_at(times),
                              .births = make_hand_births(outgoing, {})};
}

step_result<std::vector<step_input>> find_layer_result(several_ring_layer& layer)
{
    return skeleton_solver::detail::find_children_of_several_rings(layer.state, layer.input, layer.events,
                                                                   layer.births);
}

void expect_layer_children(several_ring_layer& layer, id_lists const& expected)
{
    EXPECT_EQ(list_children(expect_values(find_layer_result(layer))), expected);
}
}
