#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "solver_state.h"
#include "terminal_solve.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// The closed-form solve of three offset lines (events 76), called directly. The bits of the skewed rows are those of
// upstream's solveTerminalPoint at 6ae0121, and each differs under a fused or a re-ordered determinant.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::terminal_solution;

struct expected_solution
{
    vector2 position;
    double offset;
};

struct solve_row
{
    std::string name;
    terminal_setup setup;
    std::vector<double> weights; // of the square's four walls
    std::optional<expected_solution> expected;
};

[[nodiscard]] terminal_setup make_solve_setup(std::vector<turned_wall> turned);
[[nodiscard]] terminal_setup make_outward_setup();
[[nodiscard]] terminal_setup make_two_parent_setup();
void check_solve(solve_row const& row);
void check_refusals(std::vector<solve_row> const& rows);

// The walls 0, 2 and 1 of the square, in that order of first sight, under the three bisectors 4, 5 and 6.
terminal_setup make_solve_setup(std::vector<turned_wall> turned)
{
    auto const parented = [](clockwise_parent_id clockwise, widdershins_parent_id widdershins) {
        return make_parented_bisector(node_id{0}, point(1, 1), clockwise, widdershins);
    };
    return terminal_setup{
        .scene = {.hand_nodes = {},
                  .bisectors = {parented(clockwise_parent_id{edge_id{0}}, widdershins_parent_id{edge_id{2}}),
                                parented(clockwise_parent_id{edge_id{1}}, widdershins_parent_id{edge_id{0}}),
                                parented(clockwise_parent_id{edge_id{2}}, widdershins_parent_id{edge_id{1}})}},
        .turned = std::move(turned)};
}

// The walls 0, 1 and 3, the last two turned about, so that every normal points outward.
terminal_setup make_outward_setup()
{
    auto const parented = [](clockwise_parent_id clockwise, widdershins_parent_id widdershins) {
        return make_parented_bisector(node_id{0}, point(1, 1), clockwise, widdershins);
    };
    return terminal_setup{
        .scene = {.hand_nodes = {},
                  .bisectors = {parented(clockwise_parent_id{edge_id{0}}, widdershins_parent_id{edge_id{1}}),
                                parented(clockwise_parent_id{edge_id{3}}, widdershins_parent_id{edge_id{0}}),
                                parented(clockwise_parent_id{edge_id{1}}, widdershins_parent_id{edge_id{3}})}},
        .turned = {{.wall = 1, .basis = point(-1, 0)}, {.wall = 3, .basis = point(1, 0)}}};
}

terminal_setup make_two_parent_setup()
{
    hand_bisector const between_two = make_parented_bisector(node_id{0}, point(1, 1), clockwise_parent_id{edge_id{0}},
                                                             widdershins_parent_id{edge_id{2}});
    return terminal_setup{.scene = {.hand_nodes = {}, .bisectors = {between_two, between_two, between_two}},
                          .turned = {}};
}

void add_triangle_solve_rows()
{
    std::vector<turned_wall> const skewed{{.wall = 0, .basis = point(0.1, 0.7)},
                                          {.wall = 1, .basis = point(0.8, -0.2)},
                                          {.wall = 2, .basis = point(-0.3, -0.9)}};
    // The walls 0, 2 and 1 meet at (1, 1) at time 1; with wall 2 at weight 3 they meet at (0.5, 1.5) at time 0.5.
    std::vector<solve_row> const solve_rows{
        {.name = "square_walls_meet_at_the_centre",
         .setup = make_solve_setup({}),
         .weights = {1, 1, 1, 1},
         .expected = expected_solution{.position = point(1, 1), .offset = 1}},
        {.name = "weights_move_the_meeting",
         .setup = make_solve_setup({}),
         .weights = {1, 1, 3, 1},
         .expected = expected_solution{.position = point(0.5, 1.5), .offset = 0.5}},
        {.name = "skewed_walls_round_as_upstream_does",
         .setup = make_solve_setup(skewed),
         .weights = {1, 1, 1.3, 1},
         .expected =
             expected_solution{.position = point(0.923821039903265, 1.097944377267231), .offset = 0.5368802902055623}},
        {.name = "skewed_weighted_walls_round_as_upstream_does",
         .setup = make_solve_setup(skewed),
         .weights = {1.1, 1.7, 1.3, 1},
         .expected = expected_solution{.position = point(0.8744493392070486, 0.7422907488986785),
                                       .offset = 0.48898678414096913}},
        {.name = "singular_determinant_is_refused",
         .setup = make_solve_setup({{.wall = 2, .basis = point(0, 1)}}),
         .weights = {1, 1, 1, 1},
         .expected = std::nullopt},
        // The lines of the walls 0, 2 and 1 all pass through (0.2, 0.1), so the offset is 0 but for rounding, which
        // takes it below.
        {.name = "negative_offset_within_the_bound_is_accepted",
         .setup = make_solve_setup({{.wall = 0, .basis = point(0.2, 0.1)},
                                    {.wall = 1, .basis = point(0.2, -1.9)},
                                    {.wall = 2, .basis = point(-1.8, -1.9)}}),
         .weights = {1, 1, 1, 1},
         .expected = expected_solution{.position = point(0.2, 0.10000000000000014), .offset = -2.7755575615628914e-17}},
        // The lines meet at (-1, 1) at the offset -1.
        {.name = "negative_offset_beyond_the_bound_is_refused",
         .setup = make_outward_setup(),
         .weights = {1, 1, 1, 1},
         .expected = std::nullopt},
        {.name = "two_distinct_parents_are_refused",
         .setup = make_two_parent_setup(),
         .weights = {1, 1, 1, 1},
         .expected = std::nullopt}};
    for (solve_row const& row : solve_rows)
    {
        add_test("skeleton.solve_stages.triangle.solve." + row.name, [row] { check_solve(row); });
    }
    std::vector<solve_row> refusals;
    std::ranges::copy_if(solve_rows, std::back_inserter(refusals),
                         [](solve_row const& row) { return !row.expected.has_value(); });
    add_test("skeleton.solve_stages.triangle.solve.every_refusal_answers_nothing",
             [refusals] { check_refusals(refusals); });
}

void check_refusals(std::vector<solve_row> const& rows)
{
    for (solve_row const& row : rows)
    {
        SCOPED_TRACE(row.name);
        check_solve(row);
    }
}

void check_solve(solve_row const& row)
{
    solver_state state = make_terminal_state(row.setup);
    state.graph.exterior_weights = row.weights;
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
