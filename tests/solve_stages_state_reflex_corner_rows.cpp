#include "solve_stages_state_reflex_corner_rows.h"

#include "bisection.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "solve_stages_checks.h"
#include "solver_state.h"
#include "test_registry.h"
#include "vector_math.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cmath>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::bisection;
using skeleton_solver::detail::create_bisector;
using skeleton_solver::detail::cross;
using skeleton_solver::detail::dot;
using skeleton_solver::detail::edge_rank;
using skeleton_solver::detail::get_clockwise_parent;
using skeleton_solver::detail::get_edge;
using skeleton_solver::detail::get_edge_rank;
using skeleton_solver::detail::get_wall_basis;
using skeleton_solver::detail::get_widdershins_parent;
using skeleton_solver::detail::initialise_wavefront;
using skeleton_solver::detail::is_reflex;
using skeleton_solver::detail::make_solver_state;
using skeleton_solver::detail::sine_bar;
using skeleton_solver::detail::solver_state;

inline constexpr std::string_view reflex_corners_name_root = "skeleton.solve_stages.state.reflex_corners.";

enum class turn_sign { negative, zero, positive, any };
enum class resolution_reach { inside_resolution, outside_resolution, any };

struct reading_expectation
{
    turn_sign walls_turn_sign;
    resolution_reach walls_turn_reach;
    turn_sign bisector_lean_sign;
    bool is_reflex;
};

struct corner_row
{
    std::string name;
    std::vector<vector2> outline;
    std::vector<double> weights;
    std::vector<bool> expected_reflex_by_vertex;
};

struct vertex_reading_row
{
    std::string name;
    std::vector<vector2> outline;
    std::vector<double> weights;
    int vertex;
    reading_expectation expected;
};

struct secondary_reading_row
{
    std::string name;
    std::vector<vector2> outline;
    std::vector<double> weights;
    int clockwise_wall;
    int widdershins_wall;
    reading_expectation expected;
};

struct corner
{
    bool is_reflex{};
    double walls_turn{};
    double bisector_lean{};
    sine_bar resolution;
};

[[nodiscard]] std::vector<vector2> make_shallow_outline();
[[nodiscard]] std::vector<vector2> make_nearly_straight_outline(double offset);
[[nodiscard]] std::vector<vector2> make_hairpin_outline(double offset);
[[nodiscard]] solver_state make_corner_state(std::vector<vector2> outline, std::vector<double> weights);
[[nodiscard]] edge_id find_vertex_bisector(solver_state const& state, int vertex);
[[nodiscard]] corner read_corner(solver_state const& state, edge_id bisector);
template <typename Row, typename RowTest>
void add_row_tests(std::vector<Row> const& rows, RowTest test_row);
void add_turn_rows();
void add_vertex_reading_rows();
void add_secondary_reading_rows();
void check_corner_row(corner_row const& row);
void check_vertex_reading_row(vertex_reading_row const& row);
void check_secondary_reading_row(secondary_reading_row const& row);
void expect_reading(corner const& found, reading_expectation const& expected);
void expect_sign(double value, turn_sign expected);
void expect_reach(double turn, sine_bar resolution, resolution_reach expected);

void add_reflex_corner_rows()
{
    add_turn_rows();
    add_vertex_reading_rows();
    add_secondary_reading_rows();
}

// The oracle records no is_reflex value, so only the rule's trace gives these rows (CT.R15).
void add_turn_rows()
{
    std::vector<vector2> const square = make_square_outline();
    std::vector<vector2> const ell = make_l_outline();
    std::vector<vector2> const quadrilateral = make_quadrilateral_outline();
    std::vector<vector2> const notched{point(0, 0), point(4, 0), point(4, -3), point(-4, -3), point(-4, 3)};
    std::vector<vector2> const shallow = make_shallow_outline();
    std::vector<bool> const none_reflex{false, false, false, false};
    std::vector<bool> const reflex_at_vertex_3_of_six{false, false, false, true, false, false};
    std::vector<bool> const notched_reflex{true, false, false, false, false};
    std::vector<corner_row> const rows{{.name = "turn.convex_corner_leaning_past_its_clockwise_wall",
                                        .outline = quadrilateral,
                                        .weights = {1, 1, 1, 0.2},
                                        .expected_reflex_by_vertex = none_reflex},
                                       {.name = "turn.reflex_corner_leaning_along_its_clockwise_wall",
                                        .outline = notched,
                                        .weights = {1, 1, 1, 1, 0.2},
                                        .expected_reflex_by_vertex = notched_reflex},
                                       {.name = "turn.square_equal_weights",
                                        .outline = square,
                                        .weights = {1, 1, 1, 1},
                                        .expected_reflex_by_vertex = none_reflex},
                                       {.name = "turn.square_unequal_weights",
                                        .outline = square,
                                        .weights = {1, 0.5, 2, 0.7},
                                        .expected_reflex_by_vertex = none_reflex},
                                       {.name = "turn.l_equal_weights",
                                        .outline = ell,
                                        .weights = {1, 1, 1, 1, 1, 1},
                                        .expected_reflex_by_vertex = reflex_at_vertex_3_of_six},
                                       {.name = "turn.l_unequal_weights",
                                        .outline = ell,
                                        .weights = {1, 0.5, 2, 0.7, 1.3, 0.9},
                                        .expected_reflex_by_vertex = reflex_at_vertex_3_of_six},
                                       {.name = "turn.shallow_equal_weights",
                                        .outline = shallow,
                                        .weights = {1, 1, 1, 1, 1, 1},
                                        .expected_reflex_by_vertex = reflex_at_vertex_3_of_six},
                                       {.name = "turn.shallow_slow_wall_before_the_corner",
                                        .outline = shallow,
                                        .weights = {1, 1, 0.2, 1, 1, 1},
                                        .expected_reflex_by_vertex = reflex_at_vertex_3_of_six},
                                       {.name = "turn.shallow_fast_wall_after_the_corner",
                                        .outline = shallow,
                                        .weights = {1, 1, 1, 2, 1, 1},
                                        .expected_reflex_by_vertex = reflex_at_vertex_3_of_six},
                                       {.name = "turn.shallow_very_slow_wall_before_the_convex_corner",
                                        .outline = shallow,
                                        .weights = {1, 0.1, 1, 1, 1, 1},
                                        .expected_reflex_by_vertex = reflex_at_vertex_3_of_six},
                                       {.name = "turn.shallow_very_slow_wall_after_the_reflex_corner",
                                        .outline = shallow,
                                        .weights = {1, 1, 1, 0.1, 1, 1},
                                        .expected_reflex_by_vertex = reflex_at_vertex_3_of_six},
                                       {.name = "turn.quadrilateral_fast_wall_at_vertex_0",
                                        .outline = quadrilateral,
                                        .weights = {5, 1, 1, 1},
                                        .expected_reflex_by_vertex = none_reflex},
                                       {.name = "turn.notched_fast_wall_at_vertex_0",
                                        .outline = notched,
                                        .weights = {5, 1, 1, 1, 1},
                                        .expected_reflex_by_vertex = notched_reflex}};
    add_row_tests(rows, check_corner_row);
}

void add_vertex_reading_rows()
{
    std::vector<double> const slow_first_wall{1, 2, 1, 1, 1};
    std::vector<double> const hairpin_weights{1, 2, 3, 1, 1};
    std::vector<vertex_reading_row> const rows{{.name = "resolution.left_turn_inside_the_resolution",
                                                .outline = make_nearly_straight_outline(1e-6),
                                                .weights = slow_first_wall,
                                                .vertex = 1,
                                                .expected = {.walls_turn_sign = turn_sign::positive,
                                                             .walls_turn_reach = resolution_reach::inside_resolution,
                                                             .bisector_lean_sign = turn_sign::positive,
                                                             .is_reflex = false}},
                                               {.name = "resolution.left_turn_outside_the_resolution",
                                                .outline = make_nearly_straight_outline(1e-4),
                                                .weights = slow_first_wall,
                                                .vertex = 1,
                                                .expected = {.walls_turn_sign = turn_sign::any,
                                                             .walls_turn_reach = resolution_reach::outside_resolution,
                                                             .bisector_lean_sign = turn_sign::positive,
                                                             .is_reflex = true}},
                                               {.name = "resolution.right_turn_outside_the_resolution",
                                                .outline = make_nearly_straight_outline(-1e-4),
                                                .weights = slow_first_wall,
                                                .vertex = 1,
                                                .expected = {.walls_turn_sign = turn_sign::any,
                                                             .walls_turn_reach = resolution_reach::outside_resolution,
                                                             .bisector_lean_sign = turn_sign::any,
                                                             .is_reflex = false}},
                                               {.name = "resolution.exact_hairpin_tip",
                                                .outline = make_hairpin_outline(0),
                                                .weights = hairpin_weights,
                                                .vertex = 1,
                                                .expected = {.walls_turn_sign = turn_sign::zero,
                                                             .walls_turn_reach = resolution_reach::any,
                                                             .bisector_lean_sign = turn_sign::positive,
                                                             .is_reflex = false}},
                                               {.name = "resolution.near_hairpin_tip_inside_the_resolution",
                                                .outline = make_hairpin_outline(1e-9),
                                                .weights = hairpin_weights,
                                                .vertex = 1,
                                                .expected = {.walls_turn_sign = turn_sign::positive,
                                                             .walls_turn_reach = resolution_reach::inside_resolution,
                                                             .bisector_lean_sign = turn_sign::positive,
                                                             .is_reflex = false}},
                                               {.name = "equal_weights.hairpin_turning_left_all_one",
                                                .outline = make_hairpin_outline(1e-9),
                                                .weights = {1, 1, 1, 1, 1},
                                                .vertex = 1,
                                                .expected = {.walls_turn_sign = turn_sign::positive,
                                                             .walls_turn_reach = resolution_reach::any,
                                                             .bisector_lean_sign = turn_sign::positive,
                                                             .is_reflex = false}},
                                               {.name = "equal_weights.hairpin_turning_left_all_two_and_a_half",
                                                .outline = make_hairpin_outline(1e-9),
                                                .weights = {2.5, 2.5, 2.5, 2.5, 2.5},
                                                .vertex = 1,
                                                .expected = {.walls_turn_sign = turn_sign::positive,
                                                             .walls_turn_reach = resolution_reach::any,
                                                             .bisector_lean_sign = turn_sign::positive,
                                                             .is_reflex = false}},
                                               {.name = "equal_weights.near_straight_is_reflex_by_the_dot_test",
                                                .outline = make_nearly_straight_outline(1e-6),
                                                .weights = {1, 1, 1, 1, 1},
                                                .vertex = 1,
                                                .expected = {.walls_turn_sign = turn_sign::any,
                                                             .walls_turn_reach = resolution_reach::any,
                                                             .bisector_lean_sign = turn_sign::negative,
                                                             .is_reflex = true}}};
    add_row_tests(rows, check_vertex_reading_row);
}

void add_secondary_reading_rows()
{
    std::vector<secondary_reading_row> const rows{{.name = "secondary.slow_widdershins_wall_turns_right",
                                                   .outline = make_shallow_outline(),
                                                   .weights = {1, 1, 0.2, 1, 1, 1},
                                                   .clockwise_wall = 4,
                                                   .widdershins_wall = 2,
                                                   .expected = {.walls_turn_sign = turn_sign::negative,
                                                                .walls_turn_reach = resolution_reach::any,
                                                                .bisector_lean_sign = turn_sign::negative,
                                                                .is_reflex = false}},
                                                  {.name = "secondary.fast_clockwise_wall_turns_right",
                                                   .outline = make_shallow_outline(),
                                                   .weights = {1, 1, 1, 2, 1, 1},
                                                   .clockwise_wall = 3,
                                                   .widdershins_wall = 1,
                                                   .expected = {.walls_turn_sign = turn_sign::negative,
                                                                .walls_turn_reach = resolution_reach::any,
                                                                .bisector_lean_sign = turn_sign::negative,
                                                                .is_reflex = false}},
                                                  {.name = "secondary.walls_turning_left",
                                                   .outline = make_shallow_outline(),
                                                   .weights = {1, 1, 0.2, 1, 1, 1},
                                                   .clockwise_wall = 0,
                                                   .widdershins_wall = 2,
                                                   .expected = {.walls_turn_sign = turn_sign::positive,
                                                                .walls_turn_reach = resolution_reach::any,
                                                                .bisector_lean_sign = turn_sign::any,
                                                                .is_reflex = true}}};
    add_row_tests(rows, check_secondary_reading_row);
}

template <typename Row, typename RowTest>
void add_row_tests(std::vector<Row> const& rows, RowTest test_row)
{
    for (Row const& row : rows)
    {
        add_test(std::string{reflex_corners_name_root} + row.name, [row, test_row] { test_row(row); });
    }
}

void check_corner_row(corner_row const& row)
{
    solver_state const state = make_corner_state(row.outline, row.weights);
    std::vector<bool> actual;
    for (int vertex = 0; vertex < state.graph.num_exterior_nodes; ++vertex)
    {
        actual.push_back(is_reflex(state, find_vertex_bisector(state, vertex)));
    }
    EXPECT_EQ(actual, row.expected_reflex_by_vertex);
}

void check_vertex_reading_row(vertex_reading_row const& row)
{
    solver_state const state = make_corner_state(row.outline, row.weights);
    expect_reading(read_corner(state, find_vertex_bisector(state, row.vertex)), row.expected);
}

// The bisector of two walls, sourced at a node that is no outline vertex.
void check_secondary_reading_row(secondary_reading_row const& row)
{
    solver_state state = make_corner_state(row.outline, row.weights);
    node_id const node = add_hand_node(state.graph, point(1.234, 0.567));
    edge_id const born =
        create_bisector(state, bisection{.clockwise_parent = clockwise_parent_id{edge_id{row.clockwise_wall}},
                                         .widdershins_parent = widdershins_parent_id{edge_id{row.widdershins_wall}},
                                         .source = node});
    EXPECT_EQ(get_edge_rank(state.graph, born), edge_rank::secondary);
    expect_reading(read_corner(state, born), row.expected);
}

void expect_reading(corner const& found, reading_expectation const& expected)
{
    expect_sign(found.walls_turn, expected.walls_turn_sign);
    expect_reach(found.walls_turn, found.resolution, expected.walls_turn_reach);
    expect_sign(found.bisector_lean, expected.bisector_lean_sign);
    EXPECT_EQ(found.is_reflex, expected.is_reflex);
}

void expect_sign(double value, turn_sign expected)
{
    switch (expected)
    {
    case turn_sign::negative:
        EXPECT_LT(value, 0);
        return;
    case turn_sign::zero:
        EXPECT_EQ(value, 0);
        return;
    case turn_sign::positive:
        EXPECT_GT(value, 0);
        return;
    case turn_sign::any:
        return;
    }
}

void expect_reach(double turn, sine_bar resolution, resolution_reach expected)
{
    switch (expected)
    {
    case resolution_reach::inside_resolution:
        EXPECT_LT(std::fabs(turn), resolution.value);
        return;
    case resolution_reach::outside_resolution:
        EXPECT_GT(std::fabs(turn), resolution.value);
        return;
    case resolution_reach::any:
        return;
    }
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
    solver_state state = make_solver_state(
        make_boundary(std::move(outline), {{.start = exterior_id{0}, .count = count}}, std::move(weights)));
    initialise_wavefront(state);
    return state;
}

// initialise_wavefront gives the bisector of outline vertex v the id that follows the walls', num_exterior_nodes + v.
edge_id find_vertex_bisector(solver_state const& state, int vertex)
{
    return edge_id{state.graph.num_exterior_nodes + vertex};
}

corner read_corner(solver_state const& state, edge_id bisector)
{
    graph const& solved = state.graph;
    vector2 const clockwise_direction = get_wall_basis(solved, get_clockwise_parent(solved, bisector)).value;
    vector2 const widdershins_direction = get_wall_basis(solved, get_widdershins_parent(solved, bisector)).value;
    return corner{.is_reflex = is_reflex(state, bisector),
                  .walls_turn = cross(widdershins_direction, clockwise_direction),
                  .bisector_lean = dot(clockwise_direction, get_edge(solved, bisector).basis),
                  .resolution = state.tolerances.resolution};
}
}
