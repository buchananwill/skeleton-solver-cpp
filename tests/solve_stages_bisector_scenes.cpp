#include "solve_stages_bisector_scenes.h"

#include "bisection.h"
#include "boundary.h"
#include "solve_stages_checks.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <optional>

namespace skeleton_solver_tests::detail
{
skeleton_solver::detail::bisection make_corner_bisection()
{
    return skeleton_solver::detail::bisection{
        .clockwise_parent = skeleton_solver::clockwise_parent_id{skeleton_solver::edge_id{0}},
        .widdershins_parent = skeleton_solver::widdershins_parent_id{skeleton_solver::edge_id{3}},
        .source = skeleton_solver::node_id{0}};
}

skeleton_solver::detail::prepared_boundary make_wide_holed_boundary()
{
    return make_boundary(
        {point(0, 0), point(0, 8), point(10, 8), point(10, 0), point(4, 3), point(6, 3), point(6, 5), point(4, 5)},
        {{.start = skeleton_solver::exterior_id{0}, .count = 4},
         {.start = skeleton_solver::exterior_id{4}, .count = 4}});
}

void expect_max_offset_near(std::optional<skeleton_solver::offset_time> actual, std::optional<double> expected)
{
    if (!actual.has_value() || !expected.has_value())
    {
        EXPECT_EQ(actual.has_value(), expected.has_value());
        return;
    }
    EXPECT_NEAR(actual->value, *expected, 1e-12);
}
}
