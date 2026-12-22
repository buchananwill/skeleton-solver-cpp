#include "collision_event.h"
#include "collision_handling.h"
#include "layer_links.h"
#include "ray_intersection.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_pricing_checks.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::handle_collision_event;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::wavefront_segment;

// A bisector's pending birth as a row expects it: its parents and the links it was given.
struct expected_birth
{
    clockwise_parent_number clockwise_parent;
    widdershins_parent_number widdershins_parent;
    clockwise_number clockwise;
    widdershins_number widdershins;
};

struct collapse_row
{
    std::string name;
    hand_instigator instigator;
    hand_target target;
    collision_type type;
};

struct vertex_row
{
    std::string name;
    hand_instigator instigator;
    hand_target target;
    collision_type type;
    std::array<expected_birth, 2> births;
};

struct accepted_row
{
    std::string name;
    int accepted_edge;
    collision_event event;
};

struct unchanged_row
{
    std::string name;
    collision_event event;
    step_failure_kind failure;
};

void check_collapse(collapse_row const& row);
void check_vertex_meeting(vertex_row const& row);
void check_strike();
void check_accepted_participant_bears_nothing(accepted_row const& row);
void check_failure_changes_nothing(unchanged_row const& row);

// The square's ring of four whose node 4 is the one a row's event makes, at the event position.
inline constexpr double meeting_x = 1;
inline constexpr double meeting_y = 1;

// The births a call bore; where it failed, the row fails and the list is empty.
[[nodiscard]] std::vector<birth_token> unwrap_births(step_result<std::vector<birth_token>> const& result);
[[nodiscard]] collision_event make_pair_resolution(hand_instigator instigator, hand_target target, collision_type type);
// Bisector 5 strikes the segment of wall 3 from 7 to 4 at the cut position.
[[nodiscard]] collision_event make_strike_resolution(vector2 position, std::optional<wavefront_segment> struck);
// The bisectors of `ended` stand ended at the new node 4, at `position`, and accepted; the others do not.
void expect_ended_at_new_node(solver_state const& state, std::vector<int> const& ended, vector2 position);
void expect_births(layer_links const& layer, std::vector<expected_birth> const& expected);
void expect_nothing_changed(solver_state const& actual, solver_state const& before, layer_links const& layer);

void add_layer_handling_rows()
{
    std::vector<collapse_row> const collapses{
        {.name = "neighbours_collapse", .instigator{4}, .target{5}, .type = collision_type::interior_pair},
        {.name = "neighbours_collapse_reversed", .instigator{5}, .target{4}, .type = collision_type::interior_pair},
        {.name = "neighbours_collapse_whatever_the_type_says",
         .instigator{4},
         .target{5},
         .type = collision_type::interior_non_adjacent},
        {.name = "neighbours_collapse_of_an_event_that_is_out_of_bounds",
         .instigator{4},
         .target{5},
         .type = collision_type::out_of_bounds}};
    for (collapse_row const& row : collapses)
    {
        add_test("skeleton.solve_stages.layer_events.handle." + row.name, [row] { check_collapse(row); });
    }
    std::vector<vertex_row> const vertices{
        {.name = "two_that_are_not_neighbours_meet_at_a_vertex",
         .instigator{4},
         .target{6},
         .type = collision_type::interior_non_adjacent,
         .births = {{{.clockwise_parent{0}, .widdershins_parent{1}, .clockwise{5}, .widdershins{5}},
                     {.clockwise_parent{2}, .widdershins_parent{3}, .clockwise{7}, .widdershins{7}}}}},
        {.name = "two_that_are_not_neighbours_meet_at_a_vertex_whatever_the_type_says",
         .instigator{4},
         .target{6},
         .type = collision_type::interior_pair,
         .births = {{{.clockwise_parent{0}, .widdershins_parent{1}, .clockwise{5}, .widdershins{5}},
                     {.clockwise_parent{2}, .widdershins_parent{3}, .clockwise{7}, .widdershins{7}}}}},
        {.name = "the_vertex_of_a_reversed_pair_bears_the_instigators_births_first",
         .instigator{6},
         .target{4},
         .type = collision_type::interior_non_adjacent,
         .births = {{{.clockwise_parent{2}, .widdershins_parent{3}, .clockwise{7}, .widdershins{7}},
                     {.clockwise_parent{0}, .widdershins_parent{1}, .clockwise{5}, .widdershins{5}}}}}};
    for (vertex_row const& row : vertices)
    {
        add_test("skeleton.solve_stages.layer_events.handle." + row.name, [row] { check_vertex_meeting(row); });
    }
    add_test("skeleton.solve_stages.layer_events.handle.a_split_bears_its_two_births_and_cuts_the_wall", check_strike);
    std::vector<accepted_row> const accepted{
        {.name = "an_accepted_instigator",
         .accepted_edge = 4,
         .event = make_pair_resolution(hand_instigator{4}, hand_target{5}, collision_type::interior_pair)},
        {.name = "an_accepted_target",
         .accepted_edge = 5,
         .event = make_pair_resolution(hand_instigator{4}, hand_target{5}, collision_type::interior_pair)},
        {.name = "an_accepted_instigator_of_a_split",
         .accepted_edge = 5,
         .event = make_strike_resolution(make_cut_position(), wavefront_segment{.wall = exterior_id{3},
                                                                                .from = segment_from_id{edge_id{7}},
                                                                                .to = segment_to_id{edge_id{4}}})}};
    for (accepted_row const& row : accepted)
    {
        add_test("skeleton.solve_stages.layer_events.handle.bears_nothing_for_" + row.name,
                 [row] { check_accepted_participant_bears_nothing(row); });
    }
    std::vector<unchanged_row> const failures{
        {.name = "a_collapse_at_no_finite_position",
         .event = make_pair_resolution(hand_instigator{4}, hand_target{5}, collision_type::interior_pair),
         .failure = step_failure_kind::non_finite_node},
        {.name = "a_vertex_meeting_at_no_finite_position",
         .event = make_pair_resolution(hand_instigator{4}, hand_target{6}, collision_type::interior_non_adjacent),
         .failure = step_failure_kind::non_finite_node},
        {.name = "a_split_at_no_finite_position",
         .event = make_strike_resolution(point(not_a_number, 0), wavefront_segment{.wall = exterior_id{3},
                                                                                   .from = segment_from_id{edge_id{7}},
                                                                                   .to = segment_to_id{edge_id{4}}}),
         .failure = step_failure_kind::non_finite_node},
        {.name = "a_split_with_no_struck_segment",
         .event = make_strike_resolution(make_cut_position(), std::nullopt),
         .failure = step_failure_kind::broken_wavefront_link}};
    for (unchanged_row const& row : failures)
    {
        add_test("skeleton.solve_stages.layer_events.handle.fails_for_" + row.name,
                 [row] { check_failure_changes_nothing(row); });
    }
}

std::vector<birth_token> unwrap_births(step_result<std::vector<birth_token>> const& result)
{
    bool const is_born = std::holds_alternative<std::vector<birth_token>>(result);
    EXPECT_TRUE(is_born) << "a failure where births were expected";
    return is_born ? std::get<std::vector<birth_token>>(result) : std::vector<birth_token>{};
}

collision_event make_pair_resolution(hand_instigator instigator, hand_target target, collision_type type)
{
    return collision_event{.arrival = make_arrival(1, 1),
                           .position = point(meeting_x, meeting_y),
                           .edges = make_edge_pair(instigator, target),
                           .intersection = intersection_kind::converging,
                           .type = type,
                           .struck_segment = std::nullopt};
}

collision_event make_strike_resolution(vector2 position, std::optional<wavefront_segment> struck)
{
    return collision_event{.arrival = make_arrival(1, 1),
                           .position = position,
                           .edges = make_edge_pair(hand_instigator{5}, hand_target{3}),
                           .intersection = intersection_kind::converging,
                           .type = collision_type::interior_against_exterior,
                           .struck_segment = struck};
}

void expect_ended_at_new_node(solver_state const& state, std::vector<int> const& ended, vector2 position)
{
    ASSERT_EQ(state.graph.nodes.size(), 5U);
    expect_same_vector(state.graph.nodes[4].position, position, "the new node");
    EXPECT_EQ(list_ids(state.graph.nodes[4].in_edges.value), ended);
    for (int bisector = 4; bisector < 8; ++bisector)
    {
        bool const is_ended = std::ranges::find(ended, bisector) != ended.end();
        EXPECT_EQ(target_of(state.graph, static_cast<std::size_t>(bisector)), is_ended ? 4 : -1)
            << "target of " << bisector;
        EXPECT_EQ(state.accepted[static_cast<std::size_t>(bisector)], is_ended) << "acceptance of " << bisector;
    }
}

void expect_births(layer_links const& layer, std::vector<expected_birth> const& expected)
{
    ASSERT_EQ(layer.births.size(), expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index)
    {
        auto const token = birth_token{static_cast<int>(index)};
        expect_birth_parents(layer, token, expected[index].clockwise_parent, expected[index].widdershins_parent);
        expect_birth_links(layer, token, expected[index].clockwise, expected[index].widdershins);
    }
}

void expect_nothing_changed(solver_state const& actual, solver_state const& before, layer_links const& layer)
{
    expect_same_graph(actual.graph, before.graph);
    EXPECT_EQ(actual.accepted, before.accepted);
    expect_square_ring_unchanged(actual);
    expect_layer_empty(layer);
}

// Events 67 and 56: the pair is asked of the links, and the clockwise collider is the widdershins one's clockwise
// neighbour: 4 and 5 of the square, whichever is the instigator and whatever the event's type. The collider ends at the
// node, both are accepted and one birth takes 5's clockwise wall and 4's widdershins wall.
void check_collapse(collapse_row const& row)
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born =
        unwrap_births(handle_collision_event(state, layer, make_pair_resolution(row.instigator, row.target, row.type)));
    ASSERT_EQ(born.size(), 1U);
    EXPECT_EQ(born.front().value, 0);
    expect_ended_at_new_node(state, {4, 5}, point(meeting_x, meeting_y));
    expect_births(layer, {{.clockwise_parent{1}, .widdershins_parent{3}, .clockwise{6}, .widdershins{7}}});
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
}

// Events 58 and 67: two that are not neighbours each take the other's far wall, the instigator's birth first.
void check_vertex_meeting(vertex_row const& row)
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born =
        unwrap_births(handle_collision_event(state, layer, make_pair_resolution(row.instigator, row.target, row.type)));
    ASSERT_EQ(born.size(), 2U);
    EXPECT_EQ(born[0].value, 0);
    EXPECT_EQ(born[1].value, 1);
    expect_ended_at_new_node(state, {4, 6}, point(meeting_x, meeting_y));
    expect_births(layer, {row.births[0], row.births[1]});
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{6}, clockwise_number{-1}, widdershins_number{-1});
}

// Events 58 and 60: the instigator 5 ends at the node and is accepted; its births stand from 7 to 5's clockwise
// neighbour and from 5's widdershins neighbour to 4, and wall 3 is cut at the position.
void check_strike()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born = unwrap_births(handle_collision_event(
        state, layer,
        make_strike_resolution(make_cut_position(), wavefront_segment{.wall = exterior_id{3},
                                                                      .from = segment_from_id{edge_id{7}},
                                                                      .to = segment_to_id{edge_id{4}}})));
    ASSERT_EQ(born.size(), 2U);
    EXPECT_EQ(born[0].value, 0);
    EXPECT_EQ(born[1].value, 1);
    expect_ended_at_new_node(state, {5}, make_cut_position());
    expect_births(layer, {{.clockwise_parent{1}, .widdershins_parent{3}, .clockwise{6}, .widdershins{7}},
                          {.clockwise_parent{3}, .widdershins_parent{0}, .clockwise{4}, .widdershins{4}}});
    expect_division(layer, birth_token{0},
                    skeleton_solver::detail::division{
                        .wall = exterior_id{3}, .position = make_cut_position(), .after = birth_token{1}});
    expect_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
}

// Events 66: an event with an accepted participant bears nothing and changes nothing, and that is no failure.
void check_accepted_participant_bears_nothing(accepted_row const& row)
{
    solver_state state = make_linked_square_state();
    state.accepted[static_cast<std::size_t>(row.accepted_edge)] = true;
    solver_state const before = state;
    layer_links layer;
    EXPECT_TRUE(unwrap_births(handle_collision_event(state, layer, row.event)).empty());
    expect_nothing_changed(state, before, layer);
}

// A node cannot stand at a position that is not finite, and a split with no struck segment has nothing to cut: each
// fails before the first edit.
void check_failure_changes_nothing(unchanged_row const& row)
{
    solver_state state = make_linked_square_state();
    solver_state const before = state;
    layer_links layer;
    expect_failure(handle_collision_event(state, layer, row.event), row.failure);
    expect_nothing_changed(state, before, layer);
}
}
