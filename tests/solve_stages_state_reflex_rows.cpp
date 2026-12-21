#include "solve_stages_state_reflex_rows.h"

#include "boundary.h"
#include "edge_queries.h"
#include "solve_stages_checks.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;

struct reflex_row
{
    std::string name;
    prepared_boundary boundary;
    hand_bisector bisector;
    bool is_expected_reflex;
};

void check_is_reflex(reflex_row const& row);

void add_reflex_rows()
{
    constexpr double inward = 0.7071067811865476;
    std::vector<reflex_row> const reflex_rows{
        {.name = "l_vertex_3",
         .boundary = make_l_boundary(),
         .bisector = hand_bisector{.source = node_id{3},
                                   .clockwise_parent = clockwise_parent_id{edge_id{3}},
                                   .widdershins_parent = widdershins_parent_id{edge_id{2}},
                                   .basis = point(-inward, -inward)},
         .is_expected_reflex = true},
        {.name = "square_vertex_0",
         .boundary = make_square_boundary(),
         .bisector = make_vertex_zero_bisector(point(inward, inward)),
         .is_expected_reflex = false},
        // The oracle records no is_reflex value (ISSUE-weighted-reflex-misclassified.md).
        {.name = "weighted_convex_vertex_0",
         .boundary = make_weighted_boundary(),
         .bisector = make_vertex_zero_bisector(point(0.894427190999916, -0.4472135954999579)),
         .is_expected_reflex = false},
        {.name = "zero_dot",
         .boundary = make_square_boundary(),
         .bisector = make_vertex_zero_bisector(point(1, 0)),
         .is_expected_reflex = false},
        {.name = "not_a_number_dot_is_not_reflex_nan",
         .boundary = make_square_boundary(),
         .bisector = make_vertex_zero_bisector(point(not_a_number, 1)),
         .is_expected_reflex = false},
        // x is negative so that both products of the dot are -0 and their sum stays -0.
        {.name = "negative_zero_dot_is_not_reflex_signed_zero",
         .boundary = make_square_boundary(),
         .bisector = make_vertex_zero_bisector(point(-1, -0.0)),
         .is_expected_reflex = false}};
    for (reflex_row const& row : reflex_rows)
    {
        add_test("skeleton.solve_stages.state.is_reflex." + row.name, [row] { check_is_reflex(row); });
    }
}

void check_is_reflex(reflex_row const& row)
{
    solver_state state = skeleton_solver::detail::make_solver_state(row.boundary);
    edge_id const born = add_hand_bisector(state, row.bisector);
    EXPECT_EQ(skeleton_solver::detail::is_reflex(state.graph, born), row.is_expected_reflex);
}
}
