#include "collision_event.h"
#include "collision_handling.h"
#include "layer_links.h"
#include "ray_intersection.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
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
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::handle_collision_event;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::wavefront_segment;

struct pair_row
{
    std::string name;
    hand_instigator instigator;
    hand_target target;
    collision_type type;
    std::vector<int> ended; // the bisectors that end at the new node, by number
    std::vector<hand_birth> births;
};

struct accepted_participant_row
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

void check_pair(pair_row const& row);
void check_strike();
void check_accepted_participant_bears_nothing(accepted_participant_row const& row);
void check_failure_changes_nothing(unchanged_row const& row);

// Where the square's ring of four has the new node 4 of a pair's meeting.
[[nodiscard]] vector2 make_meeting_position();
[[nodiscard]] wavefront_segment make_struck_segment();
[[nodiscard]] collision_event make_pair_resolution(hand_instigator instigator, hand_target target, collision_type type,
                                                   vector2 position);
// Bisector 5 strikes wall 3, with `struck` as the segment, at `position`.
[[nodiscard]] collision_event make_strike_resolution(vector2 position, wavefront_segment struck);
// 4's clockwise wall with 6's widdershins wall, and 6's clockwise wall with 4's widdershins wall: the two births of a
// meeting of 4 and 6, the instigator's first.
[[nodiscard]] hand_birth make_four_clockwise_birth();
[[nodiscard]] hand_birth make_six_clockwise_birth();
// The bisectors of `ended` stand ended, retired and accepted at the new node 4, at `position`; the others do not.
void expect_ended_at_new_node(solver_state const& state, std::vector<int> const& ended, vector2 position);
void expect_nothing_changed(solver_state const& actual, solver_state const& before, layer_links const& layer);

void add_layer_handling_rows()
{
    std::vector<hand_birth> const collapse_births{
        {.clockwise_parent{1}, .widdershins_parent{3}, .clockwise{6}, .widdershins{7}, .source = 4}};
    std::vector<hand_birth> const instigator_four_births{make_four_clockwise_birth(), make_six_clockwise_birth()};
    std::vector<pair_row> const pairs{
        {.name = "neighbours_collapse",
         .instigator{4},
         .target{5},
         .type = collision_type::interior_pair,
         .ended = {4, 5},
         .births = collapse_births},
        {.name = "neighbours_collapse_reversed",
         .instigator{5},
         .target{4},
         .type = collision_type::interior_pair,
         .ended = {4, 5},
         .births = collapse_births},
        {.name = "neighbours_collapse_whatever_the_type_says",
         .instigator{4},
         .target{5},
         .type = collision_type::interior_non_adjacent,
         .ended = {4, 5},
         .births = collapse_births},
        {.name = "neighbours_collapse_of_an_event_that_is_out_of_bounds",
         .instigator{4},
         .target{5},
         .type = collision_type::out_of_bounds,
         .ended = {4, 5},
         .births = collapse_births},
        {.name = "two_that_are_not_neighbours_meet_at_a_vertex",
         .instigator{4},
         .target{6},
         .type = collision_type::interior_non_adjacent,
         .ended = {4, 6},
         .births = instigator_four_births},
        {.name = "two_that_are_not_neighbours_meet_at_a_vertex_whatever_the_type_says",
         .instigator{4},
         .target{6},
         .type = collision_type::interior_pair,
         .ended = {4, 6},
         .births = instigator_four_births},
        {.name = "two_that_are_not_neighbours_meet_at_a_vertex_of_a_phantom_event",
         .instigator{4},
         .target{6},
         .type = collision_type::phantom_divergent_offset,
         .ended = {4, 6},
         .births = instigator_four_births},
        {.name = "two_that_are_not_neighbours_meet_at_a_vertex_of_an_event_that_is_out_of_bounds",
         .instigator{4},
         .target{6},
         .type = collision_type::out_of_bounds,
         .ended = {4, 6},
         .births = instigator_four_births},
        {.name = "the_vertex_of_a_reversed_pair_bears_the_instigators_births_first",
         .instigator{6},
         .target{4},
         .type = collision_type::interior_non_adjacent,
         .ended = {4, 6},
         .births = {make_six_clockwise_birth(), make_four_clockwise_birth()}}};
    for (pair_row const& row : pairs)
    {
        add_test("skeleton.solve_stages.layer_events.handle." + row.name, [row] { check_pair(row); });
    }
    add_test("skeleton.solve_stages.layer_events.handle.a_split_bears_its_two_births_and_cuts_the_wall", check_strike);
    std::vector<accepted_participant_row> const accepted{
        {.name = "an_accepted_instigator",
         .accepted_edge = 4,
         .event = make_pair_resolution(hand_instigator{4}, hand_target{5}, collision_type::interior_pair,
                                       make_meeting_position())},
        {.name = "an_accepted_target",
         .accepted_edge = 5,
         .event = make_pair_resolution(hand_instigator{4}, hand_target{5}, collision_type::interior_pair,
                                       make_meeting_position())},
        {.name = "an_accepted_instigator_of_a_split",
         .accepted_edge = 5,
         .event = make_strike_resolution(make_cut_position(), make_struck_segment())}};
    for (accepted_participant_row const& row : accepted)
    {
        add_test("skeleton.solve_stages.layer_events.handle.bears_nothing_for_" + row.name,
                 [row] { check_accepted_participant_bears_nothing(row); });
    }
    vector2 const nowhere = point(not_a_number, 0);
    std::vector<unchanged_row> const failures{
        {.name = "a_collapse_at_no_finite_position",
         .event = make_pair_resolution(hand_instigator{4}, hand_target{5}, collision_type::interior_pair, nowhere),
         .failure = step_failure_kind::non_finite_node},
        {.name = "a_vertex_meeting_at_no_finite_position",
         .event =
             make_pair_resolution(hand_instigator{4}, hand_target{6}, collision_type::interior_non_adjacent, nowhere),
         .failure = step_failure_kind::non_finite_node},
        {.name = "a_split_at_no_finite_position",
         .event = make_strike_resolution(nowhere, make_struck_segment()),
         .failure = step_failure_kind::non_finite_node}};
    for (unchanged_row const& row : failures)
    {
        add_test("skeleton.solve_stages.layer_events.handle.fails_for_" + row.name,
                 [row] { check_failure_changes_nothing(row); });
    }
}

vector2 make_meeting_position()
{
    return point(1, 1);
}

wavefront_segment make_struck_segment()
{
    return make_wall_three_segment(strike_from_number{7}, strike_to_number{4});
}

collision_event make_pair_resolution(hand_instigator instigator, hand_target target, collision_type type,
                                     vector2 position)
{
    return collision_event{.arrival = make_arrival(1, 1),
                           .position = position,
                           .edges = make_edge_pair(instigator, target),
                           .intersection = intersection_kind::converging,
                           .type = type,
                           .struck_segment = std::nullopt};
}

collision_event make_strike_resolution(vector2 position, wavefront_segment struck)
{
    return collision_event{.arrival = make_arrival(1, 1),
                           .position = position,
                           .edges = make_edge_pair(hand_instigator{5}, hand_target{3}),
                           .intersection = intersection_kind::converging,
                           .type = collision_type::interior_against_exterior,
                           .struck_segment = struck};
}

hand_birth make_four_clockwise_birth()
{
    return hand_birth{.clockwise_parent{0}, .widdershins_parent{1}, .clockwise{5}, .widdershins{5}, .source = 4};
}

hand_birth make_six_clockwise_birth()
{
    return hand_birth{.clockwise_parent{2}, .widdershins_parent{3}, .clockwise{7}, .widdershins{7}, .source = 4};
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
        if (is_ended)
        {
            expect_retired(state, {bisector});
        }
    }
}

void expect_nothing_changed(solver_state const& actual, solver_state const& before, layer_links const& layer)
{
    expect_same_graph(actual.graph, before.graph);
    EXPECT_EQ(actual.accepted, before.accepted);
    expect_square_ring_unchanged(actual);
    expect_layer_empty(layer);
}

// Events 67, 56 and 58: the pair is asked of the links, whichever is the instigator and whatever the event's type.
// Neighbours collapse into one birth, which takes the clockwise collider's clockwise wall and the widdershins
// collider's widdershins wall; two that are not neighbours each take the other's far wall, the instigator's birth
// first.
void check_pair(pair_row const& row)
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born = expect_values(handle_collision_event(
        state, layer, make_pair_resolution(row.instigator, row.target, row.type, make_meeting_position())));
    expect_births(layer, born, row.births);
    expect_ended_at_new_node(state, row.ended, make_meeting_position());
}

// Events 58 and 60: the instigator 5 ends at the node and is accepted; its births stand from 7 to 5's clockwise
// neighbour and from 5's widdershins neighbour to 4, and wall 3 is cut at the position.
void check_strike()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born = expect_values(
        handle_collision_event(state, layer, make_strike_resolution(make_cut_position(), make_struck_segment())));
    expect_births(layer, born,
                  {{.clockwise_parent{1}, .widdershins_parent{3}, .clockwise{6}, .widdershins{7}, .source = 4},
                   {.clockwise_parent{3}, .widdershins_parent{0}, .clockwise{4}, .widdershins{4}, .source = 4}});
    expect_division(layer, birth_token{0},
                    skeleton_solver::detail::division{.wall = skeleton_solver::exterior_id{3},
                                                      .position = make_cut_position(),
                                                      .after = birth_token{1}});
    expect_ended_at_new_node(state, {5}, make_cut_position());
}

// Events 66: an event with an accepted participant bears nothing and changes nothing, and that is no failure.
void check_accepted_participant_bears_nothing(accepted_participant_row const& row)
{
    solver_state state = make_linked_square_state();
    accept_hand_edge(state, edge_id{row.accepted_edge});
    solver_state const before = state;
    layer_links layer;
    EXPECT_TRUE(expect_values(handle_collision_event(state, layer, row.event)).empty());
    expect_nothing_changed(state, before, layer);
}

// A node cannot stand at a position that is not finite: the instigator's first end fails before any edit.
void check_failure_changes_nothing(unchanged_row const& row)
{
    solver_state state = make_linked_square_state();
    solver_state const before = state;
    layer_links layer;
    expect_failure(handle_collision_event(state, layer, row.event), row.failure);
    expect_nothing_changed(state, before, layer);
}
}
