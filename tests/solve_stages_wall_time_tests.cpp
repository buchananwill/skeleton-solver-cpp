#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wall_time.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <optional>
#include <utility>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::solver_state;

void check_wall_line_is_unsigned_and_unbounded();
void check_wall_line_of_a_holed_graph_wraps_per_loop();
void check_inward_distance_is_signed();
void check_dating_wall_takes_in_edges_first();
void check_dating_wall_takes_an_out_edge();
void check_dating_wall_skips_exterior_edges();
void check_dating_wall_of_a_bare_node();
void expect_dating_wall(std::optional<exterior_id> actual, int expected);
void check_facing_walls_of_a_square_are_antiparallel();
void check_facing_walls_of_a_corridor_are_antiparallel();
void check_perpendicular_walls_are_not_antiparallel();
void check_same_way_walls_are_not_antiparallel();
void check_tilt_under_the_resolution_is_antiparallel();
void check_tilt_over_the_resolution_is_not_antiparallel();
[[nodiscard]] bool are_hand_walls_antiparallel(solver_state const& state, int clockwise, int widdershins);
[[nodiscard]] solver_state make_tilted_square_state(double tilt_in_resolutions);

void add_wall_time_rows()
{
    add_test("skeleton.solve_stages.causality.wall_line_is_unsigned_and_unbounded",
             check_wall_line_is_unsigned_and_unbounded);
    add_test("skeleton.solve_stages.causality.wall_line_of_a_holed_graph_wraps_per_loop",
             check_wall_line_of_a_holed_graph_wraps_per_loop);
    add_test("skeleton.solve_stages.causality.inward_distance_is_signed", check_inward_distance_is_signed);
    add_test("skeleton.solve_stages.causality.dating_wall_takes_in_edges_first",
             check_dating_wall_takes_in_edges_first);
    add_test("skeleton.solve_stages.causality.dating_wall_takes_an_out_edge", check_dating_wall_takes_an_out_edge);
    add_test("skeleton.solve_stages.causality.dating_wall_skips_exterior_edges",
             check_dating_wall_skips_exterior_edges);
    add_test("skeleton.solve_stages.causality.dating_wall_of_a_bare_node_is_none", check_dating_wall_of_a_bare_node);
    add_test("skeleton.solve_stages.causality.facing_walls_of_a_square_are_antiparallel",
             check_facing_walls_of_a_square_are_antiparallel);
    add_test("skeleton.solve_stages.causality.facing_walls_of_a_corridor_are_antiparallel",
             check_facing_walls_of_a_corridor_are_antiparallel);
    add_test("skeleton.solve_stages.causality.perpendicular_walls_are_not_antiparallel",
             check_perpendicular_walls_are_not_antiparallel);
    add_test("skeleton.solve_stages.causality.same_way_walls_are_not_antiparallel",
             check_same_way_walls_are_not_antiparallel);
    add_test("skeleton.solve_stages.causality.tilt_under_the_resolution_is_antiparallel",
             check_tilt_under_the_resolution_is_antiparallel);
    add_test("skeleton.solve_stages.causality.tilt_over_the_resolution_is_not_antiparallel",
             check_tilt_over_the_resolution_is_not_antiparallel);
}

void expect_dating_wall(std::optional<exterior_id> actual, int expected)
{
    if (!actual)
    {
        ADD_FAILURE() << "no dating wall where wall " << expected << " was expected";
        return;
    }
    EXPECT_EQ(actual->value, expected);
}

// The line runs past the segment's ends, and the distance has no sign.
void check_wall_line_is_unsigned_and_unbounded()
{
    solver_state const state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    EXPECT_EQ(skeleton_solver::detail::distance_to_wall_line(state.graph, exterior_id{0}, point(3, 100)), 3);
    EXPECT_EQ(skeleton_solver::detail::distance_to_wall_line(state.graph, exterior_id{0}, point(-2, 0.5)), 2);
    EXPECT_EQ(skeleton_solver::detail::distance_to_wall_line(state.graph, exterior_id{2}, point(5, -9)), 3);
}

// Wall 3 of the outline ends at node 0 and wall 7 of the hole at node 4, each at its own loop's first node.
void check_wall_line_of_a_holed_graph_wraps_per_loop()
{
    solver_state const state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    EXPECT_EQ(skeleton_solver::detail::distance_to_wall_line(state.graph, exterior_id{3}, point(3, 4)), 4);
    EXPECT_EQ(skeleton_solver::detail::distance_to_wall_line(state.graph, exterior_id{7}, point(3, 0)), 1);
}

// The inward side of wall 0 is +x, of wall 1 is -y, and of wall 3 is +y.
void check_inward_distance_is_signed()
{
    solver_state const state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    EXPECT_EQ(skeleton_solver::detail::inward_distance_from_wall(state.graph, exterior_id{0}, point(0.5, 7)), 0.5);
    EXPECT_EQ(skeleton_solver::detail::inward_distance_from_wall(state.graph, exterior_id{0}, point(-0.25, 1)), -0.25);
    EXPECT_EQ(skeleton_solver::detail::inward_distance_from_wall(state.graph, exterior_id{1}, point(1, 1.5)), 0.5);
    EXPECT_EQ(skeleton_solver::detail::inward_distance_from_wall(state.graph, exterior_id{3}, point(1, 0.75)), 0.75);
}

// Node 4 is entered by an edge of clockwise parent 1 and left by one of parent 2.
void check_dating_wall_takes_in_edges_first()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const middle = add_hand_node(state.graph, point(1, 1));
    edge_id const entering =
        add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                               .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(1, 0)});
    edge_id const leaving =
        add_hand_bisector(state, hand_bisector{.source = middle,
                                               .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(1, 0)});
    connect_hand_edge(state.graph, entering, middle);
    connect_hand_edge(state.graph, leaving, node_id{3});
    expect_dating_wall(skeleton_solver::detail::find_dating_wall(state.graph, middle), 1);
}

void check_dating_wall_takes_an_out_edge()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const first = add_hand_node(state.graph, point(1, 1));
    edge_id const leaving =
        add_hand_bisector(state, hand_bisector{.source = first,
                                               .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(1, 0)});
    connect_hand_edge(state.graph, leaving, node_id{3});
    expect_dating_wall(skeleton_solver::detail::find_dating_wall(state.graph, first), 2);
}

// Exterior node 0 has edges 3 and 0 only, and then also an interior edge of clockwise parent 1.
void check_dating_wall_skips_exterior_edges()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    EXPECT_FALSE(skeleton_solver::detail::find_dating_wall(state.graph, node_id{0}).has_value());
    edge_id const leaving =
        add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                               .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(1, 0)});
    connect_hand_edge(state.graph, leaving, node_id{2});
    expect_dating_wall(skeleton_solver::detail::find_dating_wall(state.graph, node_id{0}), 1);
}

void check_dating_wall_of_a_bare_node()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const bare = add_hand_node(state.graph, point(1, 1));
    EXPECT_FALSE(skeleton_solver::detail::find_dating_wall(state.graph, bare).has_value());
}

bool are_hand_walls_antiparallel(solver_state const& state, int clockwise, int widdershins)
{
    return skeleton_solver::detail::are_walls_antiparallel(state, clockwise_parent_id{edge_id{clockwise}},
                                                           widdershins_parent_id{edge_id{widdershins}});
}

// Wall 2 runs along (tilt, -1), whose reverse meets wall 0's (0, 1) at the sine tilt / hypot(tilt, 1), about the tilt.
solver_state make_tilted_square_state(double tilt_in_resolutions)
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    double const tilt = tilt_in_resolutions * state.tolerances.resolution.value;
    state.graph = make_scene_with_wall_basis(std::move(state.graph), exterior_id{2}, point(tilt, -1));
    return state;
}

// Wall 0 runs along (0, 1) and wall 2 along (0, -1), either way round.
void check_facing_walls_of_a_square_are_antiparallel()
{
    solver_state const state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    EXPECT_TRUE(are_hand_walls_antiparallel(state, 0, 2));
    EXPECT_TRUE(are_hand_walls_antiparallel(state, 2, 0));
}

// The outline's wall 0 along (0, 1) faces the hole's wall 7 along (0, -1) across the corridor between them.
void check_facing_walls_of_a_corridor_are_antiparallel()
{
    solver_state const state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    EXPECT_TRUE(are_hand_walls_antiparallel(state, 0, 7));
}

void check_perpendicular_walls_are_not_antiparallel()
{
    solver_state const state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    EXPECT_FALSE(are_hand_walls_antiparallel(state, 0, 1));
    EXPECT_FALSE(are_hand_walls_antiparallel(state, 1, 2));
}

// The outline's wall 0 and the hole's wall 5 both run along (0, 1): the sine is zero, and the dot's sign refuses them.
void check_same_way_walls_are_not_antiparallel()
{
    solver_state const state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    EXPECT_FALSE(are_hand_walls_antiparallel(state, 0, 5));
}

void check_tilt_under_the_resolution_is_antiparallel()
{
    EXPECT_TRUE(are_hand_walls_antiparallel(make_tilted_square_state(0.5), 0, 2));
}

void check_tilt_over_the_resolution_is_not_antiparallel()
{
    EXPECT_FALSE(are_hand_walls_antiparallel(make_tilted_square_state(2), 0, 2));
}
}
