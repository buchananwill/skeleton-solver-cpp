#include "bisection.h"
#include "boundary.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "layer.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "solver_state.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

// handle_layer (events 63 to 65, 81). Where a state has interior edges from hand-written nodes they are the square's.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::wavefront_ring;

using layer_result = step_result<std::vector<step_input>>;
using expected_children = std::vector<std::vector<int>>;

// The positions are ray intersections, so they carry the rounding of a few operations on coordinates below 10.
inline constexpr double intersection_tolerance = 1e-12;

struct born_bisector
{
    clockwise_parent_id clockwise;
    widdershins_parent_id widdershins;
    node_id source;
};

void check_square_is_solved_as_one_layer();
void check_events_are_windowed_merged_in_order_then_born();
void check_refused_window_is_narrowed_to_its_earliest_moment();
void check_layer_that_is_never_whole_is_resolved_pairwise();
void check_split_is_resolved_once_and_divides_the_ring();
void check_closure_ends_the_step();
void check_completion_becomes_the_layer();
void check_merge_of_one_unaccepted_arrival_bears_nothing();
void check_no_layer_event_changes_nothing();
void check_empty_window_beside_events_climbs_no_ladder();
void check_gathering_failure_is_returned();
void check_unanchored_merge_is_returned();
[[nodiscard]] solver_state make_wavefront_state(skeleton_solver::detail::prepared_boundary const& prepared);
// Clockwise from (width, 2), so that bisectors 4 and 5 meet at the right end and 6 and 7 at the left.
[[nodiscard]] solver_state make_rectangle_state(double width);
[[nodiscard]] solver_state make_diverging_square_state();
[[nodiscard]] solver_state make_completion_state();
[[nodiscard]] layer_result handle_members(solver_state& state, member_numbers const& members,
                                          std::vector<wavefront_ring> const& rings);
// The same with the members' rings as the links have them, which is what the driver gives.
[[nodiscard]] layer_result handle_linked_members(solver_state& state, member_numbers const& members);
void expect_children(layer_result const& result, expected_children const& expected);
void expect_position(solver_state const& state, node_id at, vector2 expected);
void expect_ended_at(solver_state const& state, member_numbers const& members, node_id at);
void expect_going_on(solver_state const& state, member_numbers const& members);
void expect_bisector(solver_state const& state, edge_id id, born_bisector const& expected);
void expect_nothing_changed(solver_state const& state, solver_state const& before);

void add_layer_rows()
{
    add_test("skeleton.solve_stages.layer.square_is_solved_as_one_layer", check_square_is_solved_as_one_layer);
    add_test("skeleton.solve_stages.layer.events_are_windowed_merged_in_order_then_born",
             check_events_are_windowed_merged_in_order_then_born);
    add_test("skeleton.solve_stages.layer.refused_window_is_narrowed_to_its_earliest_moment",
             check_refused_window_is_narrowed_to_its_earliest_moment);
    add_test("skeleton.solve_stages.layer.never_whole_is_resolved_pairwise",
             check_layer_that_is_never_whole_is_resolved_pairwise);
    add_test("skeleton.solve_stages.layer.split_is_resolved_once_and_divides_the_ring",
             check_split_is_resolved_once_and_divides_the_ring);
    add_test("skeleton.solve_stages.layer.closure_ends_the_step", check_closure_ends_the_step);
    add_test("skeleton.solve_stages.layer.completion_becomes_the_layer", check_completion_becomes_the_layer);
    add_test("skeleton.solve_stages.layer.merge_of_one_unaccepted_arrival_bears_nothing",
             check_merge_of_one_unaccepted_arrival_bears_nothing);
    add_test("skeleton.solve_stages.layer.no_layer_event_changes_nothing", check_no_layer_event_changes_nothing);
    add_test("skeleton.solve_stages.layer.empty_window_beside_events_climbs_no_ladder",
             check_empty_window_beside_events_climbs_no_ladder);
    add_test("skeleton.solve_stages.layer.gathering_failure_is_returned", check_gathering_failure_is_returned);
    add_test("skeleton.solve_stages.layer.unanchored_merge_is_returned", check_unanchored_merge_is_returned);
}

// Every bisector meets at the centre: one merge of the whole ring, which bears nothing and leaves one child of none.
void check_square_is_solved_as_one_layer()
{
    solver_state state = make_wavefront_state(make_square_boundary());

    layer_result const result = handle_linked_members(state, member_numbers{{4, 5, 6, 7}});

    expect_children(result, {std::vector<int>{}});
    ASSERT_EQ(state.graph.nodes.size(), 5U);
    expect_position(state, node_id{4}, point(1, 1));
    expect_ended_at(state, member_numbers{{4, 5, 6, 7}}, node_id{4});
    EXPECT_EQ(state.graph.edges.size(), 8U);
}

// Two merges at the offset 1 and no later event: the merge of 4 and 5 is first though it lies to the right.
void check_events_are_windowed_merged_in_order_then_born()
{
    solver_state state = make_rectangle_state(4);

    layer_result const result = handle_linked_members(state, member_numbers{{4, 5, 6, 7}});

    expect_children(result, {{8, 9}});
    ASSERT_EQ(state.graph.nodes.size(), 6U);
    ASSERT_EQ(state.graph.edges.size(), 10U);
    expect_position(state, node_id{4}, point(3, 1));
    expect_position(state, node_id{5}, point(1, 1));
    expect_ended_at(state, member_numbers{{4, 5}}, node_id{4});
    expect_ended_at(state, member_numbers{{6, 7}}, node_id{5});
    expect_bisector(state, edge_id{8},
                    {.clockwise = clockwise_parent_id{edge_id{1}},
                     .widdershins = widdershins_parent_id{edge_id{3}},
                     .source = node_id{4}});
    expect_bisector(state, edge_id{9},
                    {.clockwise = clockwise_parent_id{edge_id{3}},
                     .widdershins = widdershins_parent_id{edge_id{1}},
                     .source = node_id{5}});
    expect_going_on(state, member_numbers{{8, 9}});
}

// The long walls' bisectors meet 7.5e-9 after the ends', inside the held window and at points the floor tells apart,
// so the window's merges share edges; its earliest moment alone is whole, and bears the merge of 4 and 5 first.
void check_refused_window_is_narrowed_to_its_earliest_moment()
{
    double const width = 2 + 1.5e-8;
    solver_state state = make_rectangle_state(width);
    state.tolerances.floor = skeleton_solver::perceptual_floor_length{1e-12};
    state.tolerances.lane = skeleton_solver::detail::coaxiality_floor_length{1e-12};

    layer_result const result = handle_linked_members(state, member_numbers{{4, 5, 6, 7}});

    expect_children(result, {{8, 9}});
    ASSERT_EQ(state.graph.nodes.size(), 6U);
    expect_position(state, node_id{4}, point(width - 1, 1));
    expect_position(state, node_id{5}, point(1, 1));
    expect_ended_at(state, member_numbers{{4, 5}}, node_id{4});
    expect_ended_at(state, member_numbers{{6, 7}}, node_id{5});
}

// The given ring holds no merge of 6 and 7, so neither the window nor its earliest moment is whole: the events are
// taken by their place, the left pair first.
void check_layer_that_is_never_whole_is_resolved_pairwise()
{
    solver_state state = make_rectangle_state(4);

    layer_result const result = handle_members(state, member_numbers{{4, 5, 6, 7}}, make_rings({ring_numbers{{4, 5}}}));

    expect_children(result, {{8, 9}});
    ASSERT_EQ(state.graph.nodes.size(), 6U);
    expect_position(state, node_id{4}, point(1, 1));
    expect_position(state, node_id{5}, point(3, 1));
    expect_ended_at(state, member_numbers{{6, 7}}, node_id{4});
    expect_ended_at(state, member_numbers{{4, 5}}, node_id{5});
    expect_bisector(state, edge_id{8},
                    {.clockwise = clockwise_parent_id{edge_id{3}},
                     .widdershins = widdershins_parent_id{edge_id{1}},
                     .source = node_id{4}});
}

// A notch in the top of an 8 by 4 rectangle: its reflex bisector, 10, strikes the bottom wall at the offset
// 1 / (1 + sqrt(10)). The wall is listed twice among the step's parents, so the split is priced twice and the second
// is void.
void check_split_is_resolved_once_and_divides_the_ring()
{
    solver_state state = make_wavefront_state(
        make_boundary({point(0, 0), point(0, 4), point(3, 4), point(4, 1), point(5, 4), point(8, 4), point(8, 0)},
                      {{.start = exterior_id{0}, .count = 7}}));

    layer_result const result = handle_linked_members(state, member_numbers{{7, 8, 9, 10, 11, 12, 13}});

    expect_children(result, {{11, 12, 13, 14}, {7, 8, 9, 15}});
    ASSERT_EQ(state.graph.nodes.size(), 8U);
    ASSERT_EQ(state.graph.edges.size(), 16U);
    expect_position(state, node_id{7}, point(4, 0.24025307335204218));
    expect_ended_at(state, member_numbers{{10}}, node_id{7});
    expect_going_on(state, member_numbers{{7, 8, 9, 11, 12, 13}});
    expect_bisector(state, edge_id{14},
                    {.clockwise = clockwise_parent_id{edge_id{3}},
                     .widdershins = widdershins_parent_id{edge_id{6}},
                     .source = node_id{7}});
    expect_bisector(state, edge_id{15},
                    {.clockwise = clockwise_parent_id{edge_id{6}},
                     .widdershins = widdershins_parent_id{edge_id{2}},
                     .source = node_id{7}});
}

// Three bisectors from one corner meet no pair, and close where they start.
void check_closure_ends_the_step()
{
    solver_state state = make_terminal_state(
        {.scene = {.hand_nodes = {},
                   .bisectors = {make_parallel_parented(node_id{0}, point(0, 1)),
                                 make_parallel_parented(node_id{0}, point(diagonal_unit, diagonal_unit)),
                                 make_parallel_parented(node_id{0}, point(1, 0))}},
         .turned = {}});

    layer_result const result = handle_members(state, member_numbers{{4, 5, 6}}, make_rings({ring_numbers{{4, 5, 6}}}));

    expect_children(result, {});
    EXPECT_EQ(state.graph.nodes.size(), 4U);
    expect_ended_at(state, member_numbers{{4, 5, 6}}, node_id{0});
    expect_retired(state, {4, 5, 6});
    for (skeleton_solver::interior_edge const& closed : state.graph.interior_edges)
    {
        EXPECT_TRUE(closed.culled) << "edge " << closed.edge_id.value;
    }
    expect_coaxial_completions(state, 0);
}

// The completion of 4 with 5 is the layer's one event: it merges on the ring and bears the bisector of the gap.
void check_completion_becomes_the_layer()
{
    solver_state state = make_completion_state();

    layer_result const result = handle_members(state, member_numbers{{4, 5, 6}}, make_rings({ring_numbers{{4, 5, 6}}}));

    expect_children(result, {{6, 7}});
    ASSERT_EQ(state.graph.nodes.size(), 8U);
    expect_position(state, node_id{7}, point(0.5, 1.0307764064044151));
    expect_ended_at(state, member_numbers{{4, 5}}, node_id{7});
    expect_going_on(state, member_numbers{{6, 7}});
    expect_bisector(state, edge_id{7},
                    {.clockwise = clockwise_parent_id{edge_id{0}},
                     .widdershins = widdershins_parent_id{edge_id{2}},
                     .source = node_id{7}});
    expect_coaxial_completions(state, 1);
}

// The ladder completes 4 with the accepted 5 all the same, and a merge with one arrival left does nothing.
void check_merge_of_one_unaccepted_arrival_bears_nothing()
{
    solver_state state = make_completion_state();
    accept_hand_edge(state, edge_id{5});

    layer_result const result = handle_members(state, member_numbers{{4, 5, 6}}, make_rings({ring_numbers{{4, 5, 6}}}));

    expect_children(result, {{4, 6}});
    EXPECT_EQ(state.graph.nodes.size(), 7U);
    EXPECT_EQ(state.graph.edges.size(), 7U);
    expect_going_on(state, member_numbers{{4, 6}});
    expect_coaxial_completions(state, 1);
}

void check_no_layer_event_changes_nothing()
{
    solver_state state = make_diverging_square_state();
    solver_state const before = state;

    layer_result const result = handle_members(state, member_numbers{{4, 5, 6}}, make_rings({ring_numbers{{4, 5, 6}}}));

    expect_failure(result, step_failure_kind::no_layer_event);
    expect_nothing_changed(state, before);
}

// A memoised event at an infinite offset compares with nothing, its own self included, so the window is empty: the step
// has an event and climbs no ladder, resolves nothing and goes on whole.
void check_empty_window_beside_events_climbs_no_ladder()
{
    solver_state state = make_diverging_square_state();
    state.memo.events.insert_or_assign(
        {4, 5},
        make_hand_events({{.distance{positive_infinity}, .position = point(1, 1), .instigator{4}, .target{5}}}));
    solver_state const before = state;

    layer_result const result = handle_members(state, member_numbers{{4, 5, 6}}, make_rings({ring_numbers{{4, 5, 6}}}));

    expect_children(result, {{4, 5, 6}});
    expect_nothing_changed(state, before);
}

void check_gathering_failure_is_returned()
{
    solver_state state = make_broken_double_strike_state();
    solver_state const before = state;

    layer_result const result = handle_members(state, member_numbers{{4, 6, 5}}, make_rings({ring_numbers{{4, 6, 5}}}));

    expect_failure(result, step_failure_kind::broken_wavefront_link);
    expect_nothing_changed(state, before);
}

// With no floor no point is near another, so no merge is anchored.
void check_unanchored_merge_is_returned()
{
    solver_state state = make_wavefront_state(make_square_boundary());
    state.tolerances.floor = skeleton_solver::perceptual_floor_length{0};
    solver_state const before = state;

    layer_result const result = handle_linked_members(state, member_numbers{{4, 5, 6, 7}});

    expect_failure(result, step_failure_kind::unanchored_merge);
    expect_nothing_changed(state, before);
}

solver_state make_wavefront_state(skeleton_solver::detail::prepared_boundary const& prepared)
{
    solver_state state = skeleton_solver::detail::make_solver_state(prepared);
    skeleton_solver::detail::initialise_wavefront(state);
    return state;
}

solver_state make_rectangle_state(double width)
{
    return make_wavefront_state(make_boundary({point(width, 2), point(width, 0), point(0, 0), point(0, 2)},
                                              {{.start = exterior_id{0}, .count = 4}}));
}

// Three rays leaving one centre from beyond it: no pair meets and no rung applies.
solver_state make_diverging_square_state()
{
    wall_pair const parents{.clockwise = clockwise_parent_id{edge_id{0}},
                            .widdershins = widdershins_parent_id{edge_id{2}}};
    return make_terminal_state(make_diverging_setup({parents, parents, parents}, {}));
}

// The triangle rows' completion scene, linked as one ring.
solver_state make_completion_state()
{
    solver_state state = make_terminal_state(
        {.scene = {.hand_nodes = {point(0.5, 0), point(1, 2), point(3, 3)},
                   .bisectors = {make_parallel_parented(node_id{4}, point(0, 1)),
                                 make_parented_bisector(node_id{5}, point(0, -1), clockwise_parent_id{edge_id{0}},
                                                        widdershins_parent_id{edge_id{1}}),
                                 make_parented_bisector(node_id{6}, point(1, 0), clockwise_parent_id{edge_id{3}},
                                                        widdershins_parent_id{edge_id{1}})}},
         .turned = {}});
    link_ring(state, {4, 5, 6});
    return state;
}

layer_result handle_members(solver_state& state, member_numbers const& members,
                            std::vector<wavefront_ring> const& rings)
{
    return skeleton_solver::detail::handle_layer(state, step_input{.members = make_edge_ids(members.value)}, rings);
}

layer_result handle_linked_members(solver_state& state, member_numbers const& members)
{
    std::vector<wavefront_ring> const rings = skeleton_solver::detail::find_rings(state, make_edge_ids(members.value));
    return handle_members(state, members, rings);
}

void expect_children(layer_result const& result, expected_children const& expected)
{
    std::vector<step_input> const children = expect_values(result);
    EXPECT_EQ(list_id_groups(children, [](step_input const& child) { return child.members; }), expected);
}

void expect_position(solver_state const& state, node_id at, vector2 expected)
{
    vector2 const actual = skeleton_solver::detail::get_node(state.graph, at).position;
    EXPECT_NEAR(actual.x, expected.x, intersection_tolerance) << "node " << at.value;
    EXPECT_NEAR(actual.y, expected.y, intersection_tolerance) << "node " << at.value;
}

void expect_ended_at(solver_state const& state, member_numbers const& members, node_id at)
{
    for (int const member : members.value)
    {
        EXPECT_EQ(target_of(state.graph, static_cast<std::size_t>(member)), at.value) << "target of " << member;
        EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{member})) << "acceptance of " << member;
    }
}

void expect_going_on(solver_state const& state, member_numbers const& members)
{
    for (int const member : members.value)
    {
        EXPECT_EQ(target_of(state.graph, static_cast<std::size_t>(member)), -1) << "target of " << member;
        EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{member})) << "acceptance of " << member;
    }
}

void expect_bisector(solver_state const& state, edge_id id, born_bisector const& expected)
{
    skeleton_solver::interior_edge const& born = skeleton_solver::detail::get_interior_edge(state.graph, id);
    EXPECT_EQ(born.clockwise_parent.value, expected.clockwise.value) << "clockwise parent of " << id.value;
    EXPECT_EQ(born.widdershins_parent.value, expected.widdershins.value) << "widdershins parent of " << id.value;
    EXPECT_EQ(skeleton_solver::detail::get_edge(state.graph, id).source, expected.source) << "source of " << id.value;
}

void expect_nothing_changed(solver_state const& state, solver_state const& before)
{
    expect_same_graph(state.graph, before.graph);
    EXPECT_EQ(state.accepted, before.accepted);
    EXPECT_EQ(state.diagnostics.size(), before.diagnostics.size());
}
}
