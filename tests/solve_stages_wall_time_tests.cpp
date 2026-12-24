#include "boundary.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wall_time.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;

void check_wall_line_is_unsigned_and_unbounded();
void check_wall_line_of_a_holed_graph_wraps_per_loop();
void check_inward_distance_is_signed();
void check_dating_wall_takes_in_edges_first();
void check_dating_wall_takes_an_out_edge();
void check_dating_wall_skips_exterior_edges();
void check_dating_wall_of_a_bare_node();
void expect_dating_wall(std::optional<exterior_id> actual, int expected);

// A pair of walls, and the basis that replaces the widdershins wall's own where one is given.
struct antiparallel_row
{
    std::string name;
    prepared_boundary boundary;
    clockwise_parent_id clockwise;
    widdershins_parent_id widdershins;
    std::optional<vector2> widdershins_basis;
    bool is_antiparallel;
};

[[nodiscard]] std::vector<antiparallel_row> make_antiparallel_rows();
void check_antiparallel(antiparallel_row const& row);
[[nodiscard]] clockwise_parent_id make_clockwise(int wall);
[[nodiscard]] widdershins_parent_id make_widdershins(int wall);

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
    for (antiparallel_row const& row : make_antiparallel_rows())
    {
        add_test("skeleton.solve_stages.wall_time." + row.name, [row] { check_antiparallel(row); });
    }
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

clockwise_parent_id make_clockwise(int wall)
{
    return clockwise_parent_id{edge_id{wall}};
}

widdershins_parent_id make_widdershins(int wall)
{
    return widdershins_parent_id{edge_id{wall}};
}

// On the square wall 0 runs along (0, 1), wall 1 along (1, 0) and wall 2 along (0, -1); on the holed boundary the
// outline's wall 0 runs along (0, 1), the hole's wall 5 along (0, 1) too, and the hole's wall 7 along (0, -1).
std::vector<antiparallel_row> make_antiparallel_rows()
{
    double const resolution =
        skeleton_solver::detail::make_solver_state(make_square_boundary()).tolerances.resolution.value;
    return {
        {.name = "facing_walls_of_a_square_are_antiparallel",
         .boundary = make_square_boundary(),
         .clockwise = make_clockwise(0),
         .widdershins = make_widdershins(2),
         .widdershins_basis = std::nullopt,
         .is_antiparallel = true},
        {.name = "facing_walls_the_other_way_round_are_antiparallel",
         .boundary = make_square_boundary(),
         .clockwise = make_clockwise(2),
         .widdershins = make_widdershins(0),
         .widdershins_basis = std::nullopt,
         .is_antiparallel = true},
        {.name = "facing_walls_of_a_corridor_are_antiparallel",
         .boundary = make_holed_boundary(),
         .clockwise = make_clockwise(0),
         .widdershins = make_widdershins(7),
         .widdershins_basis = std::nullopt,
         .is_antiparallel = true},
        {.name = "perpendicular_walls_are_not_antiparallel",
         .boundary = make_square_boundary(),
         .clockwise = make_clockwise(0),
         .widdershins = make_widdershins(1),
         .widdershins_basis = std::nullopt,
         .is_antiparallel = false},
        {.name = "perpendicular_walls_further_round_are_not_antiparallel",
         .boundary = make_square_boundary(),
         .clockwise = make_clockwise(1),
         .widdershins = make_widdershins(2),
         .widdershins_basis = std::nullopt,
         .is_antiparallel = false},
        // The sine is zero, and the dot's sign refuses them.
        {.name = "same_way_walls_are_not_antiparallel",
         .boundary = make_holed_boundary(),
         .clockwise = make_clockwise(0),
         .widdershins = make_widdershins(5),
         .widdershins_basis = std::nullopt,
         .is_antiparallel = false},
        // The reverse of (tilt, -1) meets (0, 1) at the sine tilt / hypot(tilt, 1), about the tilt.
        {.name = "tilt_under_the_resolution_is_antiparallel",
         .boundary = make_square_boundary(),
         .clockwise = make_clockwise(0),
         .widdershins = make_widdershins(2),
         .widdershins_basis = point(0.5 * resolution, -1),
         .is_antiparallel = true},
        {.name = "tilt_over_the_resolution_is_not_antiparallel",
         .boundary = make_square_boundary(),
         .clockwise = make_clockwise(0),
         .widdershins = make_widdershins(2),
         .widdershins_basis = point(2 * resolution, -1),
         .is_antiparallel = false},
        // The squares of 1e-200 underflow, so the bar is zero and no sine is under it; causality's root of squares
        // would scale the bar to 1e-200 and find these walls antiparallel (node 8 43).
        {.name = "facing_walls_of_a_tiny_basis_are_not_antiparallel",
         .boundary = make_square_boundary(),
         .clockwise = make_clockwise(0),
         .widdershins = make_widdershins(2),
         .widdershins_basis = point(0, -1e-200),
         .is_antiparallel = false},
        // The squares of 1e200 overflow, so the bar is infinite and the sine of 45 degrees is under it; causality's
        // root of squares would keep the bar finite and find these walls not antiparallel (node 8 43).
        {.name = "walls_at_45_degrees_of_a_huge_basis_are_antiparallel",
         .boundary = make_square_boundary(),
         .clockwise = make_clockwise(0),
         .widdershins = make_widdershins(2),
         .widdershins_basis = point(-1e200, -1e200),
         .is_antiparallel = true},
    };
}

void check_antiparallel(antiparallel_row const& row)
{
    solver_state state = skeleton_solver::detail::make_solver_state(row.boundary);
    if (row.widdershins_basis)
    {
        state.graph = make_scene_with_wall_basis(std::move(state.graph), exterior_id{row.widdershins.value.value},
                                                 *row.widdershins_basis);
    }
    EXPECT_EQ(skeleton_solver::detail::are_walls_antiparallel(state, row.clockwise, row.widdershins),
              row.is_antiparallel);
}
}
