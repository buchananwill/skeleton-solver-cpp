#include "solve_stages_state_reflex_corner_rows.h"

#include "bisection.h"
#include "boundary.h"
#include "edge_queries.h"
#include "solve_stages_checks.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cmath>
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
using skeleton_solver::detail::bisection;
using skeleton_solver::detail::create_bisector;
using skeleton_solver::detail::edge_rank;
using skeleton_solver::detail::get_clockwise_parent;
using skeleton_solver::detail::get_edge;
using skeleton_solver::detail::get_edge_rank;
using skeleton_solver::detail::get_widdershins_parent;
using skeleton_solver::detail::initialise_wavefront;
using skeleton_solver::detail::is_reflex;
using skeleton_solver::detail::make_solver_state;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::to_edge_id;

struct corner_row
{
    std::string name;
    std::vector<vector2> outline;
    std::vector<double> weights;
    std::vector<bool> expected_reflex; // by vertex
};

// The walls' turn from the widdershins parent into the clockwise one, and the bisector against the clockwise parent.
struct corner
{
    bool is_reflex;
    double cross;
    double dot;
    double resolution;
};

[[nodiscard]] std::vector<vector2> make_shallow_outline();
[[nodiscard]] std::vector<vector2> make_nearly_straight_outline(double offset);
[[nodiscard]] std::vector<vector2> make_hairpin_outline(double offset);
[[nodiscard]] solver_state make_corner_state(std::vector<vector2> outline, std::vector<double> weights);
[[nodiscard]] corner read_corner(solver_state const& state, edge_id bisector);
[[nodiscard]] corner corner_at(std::vector<vector2> outline, std::vector<double> weights, int vertex);
[[nodiscard]] corner secondary_corner(std::vector<vector2> outline, std::vector<double> weights, int clockwise_wall,
                                      int widdershins_wall);
void check_corner_row(corner_row const& row);
void add_turn_rows();
void add_resolution_rows();
void add_equal_weight_rows();
void add_secondary_rows();
void check_inside_resolution_left_turn();
void check_outside_resolution_left_turn();
void check_outside_resolution_right_turn();
void check_exact_hairpin();
void check_near_hairpin_inside_resolution();
void check_equal_weight_hairpin(std::vector<double> const& weights);
void check_equal_weight_near_straight();
void check_secondary_slow_widdershins_wall();
void check_secondary_fast_clockwise_wall();
void check_secondary_left_turn();

void add_reflex_corner_rows()
{
    add_turn_rows();
    add_resolution_rows();
    add_equal_weight_rows();
    add_secondary_rows();
}

void add_turn_rows()
{
    std::vector<vector2> const square{point(0, 0), point(0, 2), point(2, 2), point(2, 0)};
    std::vector<vector2> const ell{point(0, 0), point(0, 4), point(2, 4), point(2, 2), point(4, 2), point(4, 0)};
    std::vector<vector2> const quadrilateral{point(0, 0), point(0, 2), point(4, 2), point(4, -3)};
    std::vector<vector2> const notched{point(0, 0), point(4, 0), point(4, -3), point(-4, -3), point(-4, 3)};
    std::vector<vector2> const shallow = make_shallow_outline();
    std::vector<bool> const none_reflex{false, false, false, false};
    std::vector<bool> const reflex_at_vertex_3_of_six{false, false, false, true, false, false};
    std::vector<bool> const notched_reflex{true, false, false, false, false};
    std::vector<corner_row> const rows{
        {.name = "convex_corner_leaning_past_its_clockwise_wall",
         .outline = quadrilateral,
         .weights = {1, 1, 1, 0.2},
         .expected_reflex = none_reflex},
        {.name = "reflex_corner_leaning_along_its_clockwise_wall",
         .outline = notched,
         .weights = {1, 1, 1, 1, 0.2},
         .expected_reflex = notched_reflex},
        {.name = "square_equal_weights", .outline = square, .weights = {1, 1, 1, 1}, .expected_reflex = none_reflex},
        {.name = "square_unequal_weights",
         .outline = square,
         .weights = {1, 0.5, 2, 0.7},
         .expected_reflex = none_reflex},
        {.name = "l_equal_weights",
         .outline = ell,
         .weights = {1, 1, 1, 1, 1, 1},
         .expected_reflex = reflex_at_vertex_3_of_six},
        {.name = "l_unequal_weights",
         .outline = ell,
         .weights = {1, 0.5, 2, 0.7, 1.3, 0.9},
         .expected_reflex = reflex_at_vertex_3_of_six},
        {.name = "shallow_equal_weights",
         .outline = shallow,
         .weights = {1, 1, 1, 1, 1, 1},
         .expected_reflex = reflex_at_vertex_3_of_six},
        {.name = "shallow_slow_wall_before_the_corner",
         .outline = shallow,
         .weights = {1, 1, 0.2, 1, 1, 1},
         .expected_reflex = reflex_at_vertex_3_of_six},
        {.name = "shallow_fast_wall_after_the_corner",
         .outline = shallow,
         .weights = {1, 1, 1, 2, 1, 1},
         .expected_reflex = reflex_at_vertex_3_of_six},
        {.name = "shallow_very_slow_wall_before_the_convex_corner",
         .outline = shallow,
         .weights = {1, 0.1, 1, 1, 1, 1},
         .expected_reflex = reflex_at_vertex_3_of_six},
        {.name = "shallow_very_slow_wall_after_the_reflex_corner",
         .outline = shallow,
         .weights = {1, 1, 1, 0.1, 1, 1},
         .expected_reflex = reflex_at_vertex_3_of_six},
        {.name = "quadrilateral_fast_wall_at_vertex_0",
         .outline = quadrilateral,
         .weights = {5, 1, 1, 1},
         .expected_reflex = none_reflex},
        {.name = "notched_fast_wall_at_vertex_0",
         .outline = notched,
         .weights = {5, 1, 1, 1, 1},
         .expected_reflex = notched_reflex}};
    for (corner_row const& row : rows)
    {
        add_test("skeleton.solve_stages.state.reflex_corners.turn." + row.name, [row] { check_corner_row(row); });
    }
}

void check_corner_row(corner_row const& row)
{
    solver_state const state = make_corner_state(row.outline, row.weights);
    auto const count = static_cast<int>(row.outline.size());
    std::vector<bool> actual;
    for (int vertex = 0; vertex < count; ++vertex)
    {
        actual.push_back(is_reflex(state, edge_id{count + vertex}));
    }
    EXPECT_EQ(actual, row.expected_reflex);
}

void add_resolution_rows()
{
    std::string const prefix = "skeleton.solve_stages.state.reflex_corners.resolution.";
    add_test(prefix + "left_turn_inside_the_resolution", check_inside_resolution_left_turn);
    add_test(prefix + "left_turn_outside_the_resolution", check_outside_resolution_left_turn);
    add_test(prefix + "right_turn_outside_the_resolution", check_outside_resolution_right_turn);
    add_test(prefix + "exact_hairpin_tip", check_exact_hairpin);
    add_test(prefix + "near_hairpin_tip_inside_the_resolution", check_near_hairpin_inside_resolution);
}

void check_inside_resolution_left_turn()
{
    corner const found = corner_at(make_nearly_straight_outline(1e-6), {1, 2, 1, 1, 1}, 1);
    EXPECT_GT(found.cross, 0);
    EXPECT_LT(std::fabs(found.cross), found.resolution);
    EXPECT_GT(found.dot, 0);
    EXPECT_FALSE(found.is_reflex);
}

void check_outside_resolution_left_turn()
{
    corner const found = corner_at(make_nearly_straight_outline(1e-4), {1, 2, 1, 1, 1}, 1);
    EXPECT_GT(std::fabs(found.cross), found.resolution);
    EXPECT_GT(found.dot, 0);
    EXPECT_TRUE(found.is_reflex);
}

void check_outside_resolution_right_turn()
{
    corner const found = corner_at(make_nearly_straight_outline(-1e-4), {1, 2, 1, 1, 1}, 1);
    EXPECT_GT(std::fabs(found.cross), found.resolution);
    EXPECT_FALSE(found.is_reflex);
}

void check_exact_hairpin()
{
    corner const found = corner_at(make_hairpin_outline(0), {1, 2, 3, 1, 1}, 1);
    EXPECT_EQ(found.cross, 0);
    EXPECT_GT(found.dot, 0);
    EXPECT_FALSE(found.is_reflex);
}

void check_near_hairpin_inside_resolution()
{
    corner const found = corner_at(make_hairpin_outline(1e-9), {1, 2, 3, 1, 1}, 1);
    EXPECT_GT(found.cross, 0);
    EXPECT_LT(found.cross, found.resolution);
    EXPECT_GT(found.dot, 0);
    EXPECT_FALSE(found.is_reflex);
}

void add_equal_weight_rows()
{
    std::string const prefix = "skeleton.solve_stages.state.reflex_corners.equal_weights.";
    add_test(prefix + "hairpin_turning_left_all_one", [] { check_equal_weight_hairpin({1, 1, 1, 1, 1}); });
    add_test(prefix + "hairpin_turning_left_all_two_and_a_half",
             [] { check_equal_weight_hairpin({2.5, 2.5, 2.5, 2.5, 2.5}); });
    add_test(prefix + "near_straight_is_reflex_by_the_dot_test", check_equal_weight_near_straight);
}

// At equal weights the walls' turn is never asked: it says reflex here, and the dot test says not.
void check_equal_weight_hairpin(std::vector<double> const& weights)
{
    corner const found = corner_at(make_hairpin_outline(1e-9), weights, 1);
    EXPECT_GT(found.cross, 0);
    EXPECT_GT(found.dot, 0);
    EXPECT_FALSE(found.is_reflex);
}

void check_equal_weight_near_straight()
{
    corner const found = corner_at(make_nearly_straight_outline(1e-6), {1, 1, 1, 1, 1}, 1);
    EXPECT_LT(found.dot, 0);
    EXPECT_TRUE(found.is_reflex);
}

void add_secondary_rows()
{
    std::string const prefix = "skeleton.solve_stages.state.reflex_corners.secondary.";
    add_test(prefix + "slow_widdershins_wall_turns_right", check_secondary_slow_widdershins_wall);
    add_test(prefix + "fast_clockwise_wall_turns_right", check_secondary_fast_clockwise_wall);
    add_test(prefix + "walls_turning_left", check_secondary_left_turn);
}

void check_secondary_slow_widdershins_wall()
{
    corner const found = secondary_corner(make_shallow_outline(), {1, 1, 0.2, 1, 1, 1}, 4, 2);
    EXPECT_LT(found.cross, 0);
    EXPECT_LT(found.dot, 0);
    EXPECT_FALSE(found.is_reflex);
}

void check_secondary_fast_clockwise_wall()
{
    corner const found = secondary_corner(make_shallow_outline(), {1, 1, 1, 2, 1, 1}, 3, 1);
    EXPECT_LT(found.cross, 0);
    EXPECT_LT(found.dot, 0);
    EXPECT_FALSE(found.is_reflex);
}

void check_secondary_left_turn()
{
    corner const found = secondary_corner(make_shallow_outline(), {1, 1, 0.2, 1, 1, 1}, 0, 2);
    EXPECT_GT(found.cross, 0);
    EXPECT_TRUE(found.is_reflex);
}

// Reflex at vertex 3 only: the outline turns left from (3, 4) to (4, 2) to (6, 1).
std::vector<vector2> make_shallow_outline()
{
    return {point(0, 0), point(0, 4), point(3, 4), point(4, 2), point(6, 1), point(6, 0)};
}

// Three collinear walls but for the middle vertex, which sits `offset` off the line.
std::vector<vector2> make_nearly_straight_outline(double offset)
{
    return {point(0, 0), point(offset, 1), point(0, 2), point(2, 2), point(2, 0)};
}

// The wall out to (8, 2) comes back along itself to (4, 1 + offset); vertex 1 is its tip.
std::vector<vector2> make_hairpin_outline(double offset)
{
    return {point(0, 0), point(8, 2), point(4, 1 + offset), point(5, -3), point(1, -4)};
}

solver_state make_corner_state(std::vector<vector2> outline, std::vector<double> weights)
{
    auto const count = static_cast<int>(outline.size());
    prepared_boundary boundary = make_boundary(std::move(outline), {{.start = exterior_id{0}, .count = count}});
    boundary.weights = std::move(weights);
    solver_state state = make_solver_state(boundary);
    initialise_wavefront(state);
    return state;
}

corner read_corner(solver_state const& state, edge_id bisector)
{
    vector2 const clockwise_basis =
        get_edge(state.graph, to_edge_id(get_clockwise_parent(state.graph, bisector))).basis;
    vector2 const widdershins_basis =
        get_edge(state.graph, to_edge_id(get_widdershins_parent(state.graph, bisector))).basis;
    vector2 const bisector_basis = get_edge(state.graph, bisector).basis;
    return corner{.is_reflex = is_reflex(state, bisector),
                  .cross = widdershins_basis.x * clockwise_basis.y - widdershins_basis.y * clockwise_basis.x,
                  .dot = clockwise_basis.x * bisector_basis.x + clockwise_basis.y * bisector_basis.y,
                  .resolution = state.tolerances.resolution.value};
}

corner corner_at(std::vector<vector2> outline, std::vector<double> weights, int vertex)
{
    auto const count = static_cast<int>(outline.size());
    solver_state const state = make_corner_state(std::move(outline), std::move(weights));
    return read_corner(state, edge_id{count + vertex});
}

// The bisector of two walls, sourced at a node that is no outline vertex.
corner secondary_corner(std::vector<vector2> outline, std::vector<double> weights, int clockwise_wall,
                        int widdershins_wall)
{
    solver_state state = make_corner_state(std::move(outline), std::move(weights));
    node_id const node = add_hand_node(state.graph, point(1.234, 0.567));
    edge_id const born =
        create_bisector(state, bisection{.clockwise_parent = clockwise_parent_id{edge_id{clockwise_wall}},
                                         .widdershins_parent = widdershins_parent_id{edge_id{widdershins_wall}},
                                         .source = node});
    EXPECT_EQ(get_edge_rank(state.graph, born), edge_rank::secondary);
    return read_corner(state, born);
}
}
