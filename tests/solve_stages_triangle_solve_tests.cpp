#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "solver_state.h"
#include "terminal_solve.h"
#include "test_registry.h"
#include "tolerances.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// determinant3 and the closed-form solve of three offset lines (events 76), called directly.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::matrix3_row;
using skeleton_solver::detail::matrix3_rows;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::terminal_solution;

struct determinant_row
{
    std::string name;
    matrix3_rows rows;
    double expected;
};

struct expected_solution
{
    vector2 position;
    double offset;
};

struct solve_row
{
    std::string name;
    terminal_setup setup;
    double wall_two_weight;
    std::optional<expected_solution> expected;
};

[[nodiscard]] matrix3_rows make_rows(matrix3_row first, matrix3_row second, matrix3_row third);
[[nodiscard]] terminal_setup make_solve_setup(std::vector<turned_wall> turned);
void check_determinant(determinant_row const& row);
void check_solve(solve_row const& row);

matrix3_rows make_rows(matrix3_row first, matrix3_row second, matrix3_row third)
{
    return matrix3_rows{first, second, third};
}

// The walls 0, 2 and 1 of the square, in that order of first sight, under the three bisectors 4, 5 and 6.
terminal_setup make_solve_setup(std::vector<turned_wall> turned)
{
    auto const parented = [](int clockwise, int widdershins) {
        return make_parented_bisector(node_id{0}, point(1, 1), skeleton_solver::clockwise_parent_id{edge_id{clockwise}},
                                      skeleton_solver::widdershins_parent_id{edge_id{widdershins}});
    };
    return terminal_setup{.scene = {.hand_nodes = {}, .bisectors = {parented(0, 2), parented(1, 0), parented(2, 1)}},
                          .turned = std::move(turned)};
}

void add_triangle_solve_rows()
{
    double const nan = not_a_number;
    std::vector<determinant_row> const determinant_rows{
        {.name = "identity", .rows = make_rows({1, 0, 0}, {0, 1, 0}, {0, 0, 1}), .expected = 1},
        {.name = "exchanged_rows_change_the_sign", .rows = make_rows({0, 1, 0}, {1, 0, 0}, {0, 0, 1}), .expected = -1},
        {.name = "diagonal", .rows = make_rows({2, 0, 0}, {0, 3, 0}, {0, 0, 4}), .expected = 24},
        {.name = "general", .rows = make_rows({1, 2, 3}, {4, 5, 6}, {7, 8, 10}), .expected = -3},
        {.name = "the_square_centre_system", .rows = make_rows({1, 0, -1}, {-1, 0, -1}, {0, -1, -1}), .expected = -2},
        {.name = "zero_matrix_is_positive_zero", .rows = make_rows({0, 0, 0}, {0, 0, 0}, {0, 0, 0}), .expected = 0},
        {.name = "equal_rows_give_zero", .rows = make_rows({1, 0, -1}, {1, 0, -1}, {0, -1, -1}), .expected = 0},
        {.name = "nan_entry_nan", .rows = make_rows({nan, 0, 0}, {0, 1, 0}, {0, 0, 1}), .expected = nan}};
    for (determinant_row const& row : determinant_rows)
    {
        add_test("skeleton.solve_stages.triangle.determinant." + row.name, [row] { check_determinant(row); });
    }

    // The walls 0, 2 and 1 meet at (1, 1) at time 1; with wall 2 at weight 3 they meet at (0.5, 1.5) at time 0.5.
    std::vector<solve_row> const solve_rows{
        {.name = "square_walls_meet_at_the_centre",
         .setup = make_solve_setup({}),
         .wall_two_weight = 1,
         .expected = expected_solution{.position = point(1, 1), .offset = 1}},
        {.name = "weights_move_the_meeting",
         .setup = make_solve_setup({}),
         .wall_two_weight = 3,
         .expected = expected_solution{.position = point(0.5, 1.5), .offset = 0.5}},
        {.name = "singular_determinant_is_refused",
         .setup = make_solve_setup({{.wall = 2, .basis = point(0, 1)}}),
         .wall_two_weight = 1,
         .expected = std::nullopt},
        {.name = "negative_offset_beyond_the_bound_is_refused",
         .setup = make_solve_setup({{.wall = 1, .basis = point(-1, 0)}, {.wall = 3, .basis = point(1, 0)}}),
         .wall_two_weight = 1,
         .expected = std::nullopt}};
    for (solve_row const& row : solve_rows)
    {
        add_test("skeleton.solve_stages.triangle.solve." + row.name, [row] { check_solve(row); });
    }
}

void check_determinant(determinant_row const& row)
{
    double const actual = skeleton_solver::detail::determinant3(row.rows);
    if (std::isnan(row.expected))
    {
        EXPECT_TRUE(std::isnan(actual));
        return;
    }
    expect_bits(actual, row.expected, "determinant");
}

void check_solve(solve_row const& row)
{
    solver_state state = make_terminal_state(row.setup);
    state.graph.exterior_weights[2] = row.wall_two_weight;
    std::vector<edge_id> const ids = make_edge_ids({4, 5, 6});
    std::optional<terminal_solution> const solved = skeleton_solver::detail::solve_terminal_triangle(state.graph, ids);
    ASSERT_EQ(solved.has_value(), row.expected.has_value());
    if (solved.has_value() && row.expected.has_value())
    {
        expect_same_vector(solved->position, row.expected->position, "position");
        expect_bits(solved->offset.value, row.expected->offset, "offset");
        EXPECT_GT(solved->offset_rounding_bound.value, 0);
        EXPECT_LT(solved->offset_rounding_bound.value, 1e-12);
    }
}
}
