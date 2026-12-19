#include "causality_states.h"
#include "solver_state.h"
#include "stage_states.h"
#include "test_registry.h"
#include "wall_time.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::solver_state;

void check_line_is_unsigned_and_unbounded();
void check_line_of_a_holed_graph_wraps_per_loop();
void check_inward_distance_is_signed();
void check_dating_wall_takes_in_edges_first();
void check_dating_wall_takes_an_out_edge();
void check_dating_wall_skips_exterior_edges();
void check_dating_wall_of_a_bare_node();
void expect_wall(std::optional<exterior_id> actual, int expected);

void add_wall_time_rows()
{
    add_test("skeleton.solve_stages.causality.wall_line_is_unsigned_and_unbounded",
             check_line_is_unsigned_and_unbounded);
    add_test("skeleton.solve_stages.causality.wall_line_of_a_holed_graph_wraps_per_loop",
             check_line_of_a_holed_graph_wraps_per_loop);
    add_test("skeleton.solve_stages.causality.inward_distance_is_signed", check_inward_distance_is_signed);
    add_test("skeleton.solve_stages.causality.dating_wall_takes_in_edges_first",
             check_dating_wall_takes_in_edges_first);
    add_test("skeleton.solve_stages.causality.dating_wall_takes_an_out_edge", check_dating_wall_takes_an_out_edge);
    add_test("skeleton.solve_stages.causality.dating_wall_skips_exterior_edges",
             check_dating_wall_skips_exterior_edges);
    add_test("skeleton.solve_stages.causality.dating_wall_of_a_bare_node_is_none", check_dating_wall_of_a_bare_node);
}

void expect_wall(std::optional<exterior_id> actual, int expected)
{
    ASSERT_TRUE(actual.has_value());
    EXPECT_EQ(actual->value, expected);
}

// The line runs past the segment's ends, and the distance has no sign.
void check_line_is_unsigned_and_unbounded()
{
    solver_state const state = make_square_state_with_bisectors(0);
    EXPECT_EQ(skeleton_solver::detail::distance_to_wall_line(state.graph, exterior_id{0}, point(3, 100)), 3);
    EXPECT_EQ(skeleton_solver::detail::distance_to_wall_line(state.graph, exterior_id{0}, point(-2, 0.5)), 2);
    EXPECT_EQ(skeleton_solver::detail::distance_to_wall_line(state.graph, exterior_id{2}, point(5, -9)), 3);
}

// Wall 3 of the outline ends at node 0 and wall 7 of the hole at node 4, each at its own loop's first node.
void check_line_of_a_holed_graph_wraps_per_loop()
{
    solver_state const state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    EXPECT_EQ(skeleton_solver::detail::distance_to_wall_line(state.graph, exterior_id{3}, point(3, 4)), 4);
    EXPECT_EQ(skeleton_solver::detail::distance_to_wall_line(state.graph, exterior_id{7}, point(3, 0)), 1);
}

// The inward side of wall 0 is +x, of wall 1 is -y, and of wall 3 is +y.
void check_inward_distance_is_signed()
{
    solver_state const state = make_square_state_with_bisectors(0);
    EXPECT_EQ(skeleton_solver::detail::inward_distance_from_wall(state.graph, exterior_id{0}, point(0.5, 7)), 0.5);
    EXPECT_EQ(skeleton_solver::detail::inward_distance_from_wall(state.graph, exterior_id{0}, point(-0.25, 1)), -0.25);
    EXPECT_EQ(skeleton_solver::detail::inward_distance_from_wall(state.graph, exterior_id{1}, point(1, 1.5)), 0.5);
    EXPECT_EQ(skeleton_solver::detail::inward_distance_from_wall(state.graph, exterior_id{3}, point(1, 0.75)), 0.75);
}

// Node 4 is entered by an edge of clockwise parent 1 and left by one of parent 2.
void check_dating_wall_takes_in_edges_first()
{
    solver_state state = make_square_state_with_bisectors(0);
    node_id const middle = add_hand_node(state.graph, point(1, 1));
    edge_id const entering = add_hand_arc(state, node_id{0}, parents(1, 3), point(1, 0));
    edge_id const leaving = add_hand_arc(state, middle, parents(2, 3), point(1, 0));
    connect_hand_edge(state.graph, entering, middle);
    connect_hand_edge(state.graph, leaving, node_id{3});
    expect_wall(skeleton_solver::detail::find_dating_wall(state.graph, middle), 1);
}

void check_dating_wall_takes_an_out_edge()
{
    solver_state state = make_square_state_with_bisectors(0);
    node_id const first = add_hand_node(state.graph, point(1, 1));
    edge_id const leaving = add_hand_arc(state, first, parents(2, 3), point(1, 0));
    connect_hand_edge(state.graph, leaving, node_id{3});
    expect_wall(skeleton_solver::detail::find_dating_wall(state.graph, first), 2);
}

// Exterior node 0 has edges 3 and 0 only, and then also an interior edge of clockwise parent 1.
void check_dating_wall_skips_exterior_edges()
{
    solver_state state = make_square_state_with_bisectors(0);
    EXPECT_FALSE(skeleton_solver::detail::find_dating_wall(state.graph, node_id{0}).has_value());
    edge_id const leaving = add_hand_arc(state, node_id{0}, parents(1, 3), point(1, 0));
    connect_hand_edge(state.graph, leaving, node_id{2});
    expect_wall(skeleton_solver::detail::find_dating_wall(state.graph, node_id{0}), 1);
}

void check_dating_wall_of_a_bare_node()
{
    solver_state state = make_square_state_with_bisectors(0);
    node_id const bare = add_hand_node(state.graph, point(1, 1));
    EXPECT_FALSE(skeleton_solver::detail::find_dating_wall(state.graph, bare).has_value());
}
}
