#include "collision_event.h"
#include "edge_queries.h"
#include "layer_events.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_pricing_checks.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::offset_time;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::create_collisions;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

struct gather_order_row
{
    std::string name;
    std::vector<int> members;
    std::vector<edge_pair> expected; // each event's instigator and target
};

void check_gather_order(gather_order_row const& row);
void check_out_of_bounds_event_is_dropped();
void check_phantom_event_is_dropped();
void check_primary_reflex_instigator_meets_the_exterior_parents();
void check_exterior_parents_come_with_their_duplicates();
void check_secondary_reflex_instigator_meets_no_wall();
void check_no_members_gather_nothing();
void check_failure_of_a_pricing_is_the_failure_of_the_gathering();

[[nodiscard]] std::vector<collision_event> gather(solver_state& state, std::vector<int> const& members);
// 8 stands in for a bisector of the strip's wall 1, accepted so that it prices nothing and joins the exterior parents.
void add_accepted_wall_one_bisector(solver_state& state);

// Events 42: the events are gathered instigator by instigator in the order the members are given.
void add_layer_gather_rows()
{
    std::vector<gather_order_row> const rows{
        {.name = "in_the_given_order", .members = {4, 5}, .expected = {{4, 5}, {5, 4}}},
        {.name = "in_the_given_order_reversed", .members = {5, 4}, .expected = {{5, 4}, {4, 5}}}};
    for (gather_order_row const& row : rows)
    {
        add_test("skeleton.solve_stages.layer_events.gather." + row.name, [row] { check_gather_order(row); });
    }
    add_test("skeleton.solve_stages.layer_events.gather.an_out_of_bounds_event_is_dropped",
             check_out_of_bounds_event_is_dropped);
    add_test("skeleton.solve_stages.layer_events.gather.a_phantom_event_is_dropped", check_phantom_event_is_dropped);
    add_test("skeleton.solve_stages.layer_events.gather.a_primary_reflex_instigator_meets_the_exterior_parents",
             check_primary_reflex_instigator_meets_the_exterior_parents);
    add_test("skeleton.solve_stages.layer_events.gather.the_exterior_parents_come_with_their_duplicates",
             check_exterior_parents_come_with_their_duplicates);
    add_test("skeleton.solve_stages.layer_events.gather.a_secondary_reflex_instigator_meets_no_wall",
             check_secondary_reflex_instigator_meets_no_wall);
    add_test("skeleton.solve_stages.layer_events.gather.no_members_gather_nothing", check_no_members_gather_nothing);
    add_test("skeleton.solve_stages.layer_events.gather.a_failed_pricing_fails_the_gathering",
             check_failure_of_a_pricing_is_the_failure_of_the_gathering);
}

std::vector<collision_event> gather(solver_state& state, std::vector<int> const& members)
{
    return unwrap_events(create_collisions(state, make_edge_ids(members)));
}

void add_accepted_wall_one_bisector(solver_state& state)
{
    accept_hand_edge(state,
                     add_hand_bisector(state, hand_bisector{.source = node_id{1},
                                                            .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                                            .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                                            .basis = point(0, -1)}));
}

// The crossing state's 4 and 5 each have one event against the other, neither of them reflex.
void check_gather_order(gather_order_row const& row)
{
    solver_state state = make_crossing_state();
    EXPECT_EQ(list_edge_pairs(gather(state, row.members)), row.expected);
}

// 4's bound of 0.5 is under its event's arrival 1, so only 5's event is left.
void check_out_of_bounds_event_is_dropped()
{
    solver_state state = make_crossing_state();
    skeleton_solver::detail::get_interior_edge(state.graph, edge_id{4}).max_offset = offset_time{0.5};
    EXPECT_EQ(list_edge_pairs(gather(state, {4, 5})), (std::vector<edge_pair>{{5, 4}}));
}

// Both bisectors arrive at -1, where each event is phantom.
void check_phantom_event_is_dropped()
{
    solver_state state = make_negative_pair_state();
    EXPECT_TRUE(gather(state, {4, 5}).empty());
}

// 4 is reflex and primary. Its exterior parents are walls 3 and 1 and then 0, the first member's widdershins parent. It
// can strike wall 1 and not walls 3 and 0, which it stands behind. 8 prices nothing, being accepted.
void check_primary_reflex_instigator_meets_the_exterior_parents()
{
    solver_state state = make_double_strike_state();
    add_accepted_wall_one_bisector(state);
    std::vector<collision_event> const gathered = gather(state, {4, 8});
    ASSERT_EQ(gathered.size(), 1U);
    expect_event(gathered.front(), make_wall_one_strike(collision_type::interior_against_exterior));
}

// A wall that bounds two members is listed twice, and its event is gathered twice.
void check_exterior_parents_come_with_their_duplicates()
{
    solver_state state = make_double_strike_state();
    add_accepted_wall_one_bisector(state);
    add_accepted_wall_one_bisector(state);
    std::vector<collision_event> const gathered = gather(state, {4, 8, 9});
    ASSERT_EQ(gathered.size(), 2U);
    expect_event(gathered[0], make_wall_one_strike(collision_type::interior_against_exterior));
    expect_event(gathered[1], make_wall_one_strike(collision_type::interior_against_exterior));
}

// The primary row's 4, now sourced at a node that is not exterior but stands at the same point: its ray and its source
// offset 0 are the same, so it is reflex and still has the event against wall 1, and as a secondary instigator it is
// not priced against the walls.
void check_secondary_reflex_instigator_meets_no_wall()
{
    solver_state state = make_double_strike_state();
    add_accepted_wall_one_bisector(state);
    skeleton_solver::detail::get_edge(state.graph, edge_id{4}).source = add_hand_node(state.graph, point(0, 0));
    EXPECT_TRUE(gather(state, {4, 8}).empty());
}

// Upstream reads the first member of nothing and throws; here nothing is gathered.
void check_no_members_gather_nothing()
{
    solver_state state = make_double_strike_state();
    EXPECT_TRUE(gather(state, {}).empty());
}

// The pair 4 and 6 of the broken wall 1 fails to price, and the gathering reports that failure.
void check_failure_of_a_pricing_is_the_failure_of_the_gathering()
{
    solver_state state = make_broken_double_strike_state();
    expect_failure(create_collisions(state, make_edge_ids({4, 6})), step_failure_kind::broken_wavefront_link);
}
}
