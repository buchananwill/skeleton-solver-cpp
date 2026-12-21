#include "solve_stages_bisector_scenes.h"

#include "bisection.h"
#include "boundary.h"
#include "geometry_roles.h"
#include "same_bits.h"
#include "solve_stages_checks.h"
#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cmath>
#include <optional>
#include <utility>

namespace skeleton_solver_tests::detail
{
constexpr double decimal_tolerance = 1e-15;
// A stored bound is a root and a product.
constexpr double stored_bound_tolerance = 1e-12;

skeleton_solver::detail::bisection make_corner_bisection()
{
    return skeleton_solver::detail::bisection{
        .clockwise_parent = skeleton_solver::clockwise_parent_id{skeleton_solver::edge_id{0}},
        .widdershins_parent = skeleton_solver::widdershins_parent_id{skeleton_solver::edge_id{3}},
        .source = skeleton_solver::node_id{0}};
}

skeleton_solver::detail::prepared_boundary make_wide_holed_boundary()
{
    return make_holed_quad_boundary(
        {point(0, 0), point(0, 8), point(10, 8), point(10, 0), point(4, 3), point(6, 3), point(6, 5), point(4, 5)});
}

skeleton_solver::detail::solver_state make_state_with_parent_bases(
    skeleton_solver::detail::solver_state scene, skeleton_solver::detail::clockwise_basis clockwise,
    skeleton_solver::detail::widdershins_basis widdershins, skeleton_solver::detail::sine_bar resolution)
{
    scene.graph = make_scene_with_wall_basis(std::move(scene.graph), skeleton_solver::exterior_id{0}, clockwise.value);
    scene.graph =
        make_scene_with_wall_basis(std::move(scene.graph), skeleton_solver::exterior_id{3}, widdershins.value);
    scene.tolerances.resolution = resolution;
    return scene;
}

void expect_basis_near(skeleton_solver::vector2 actual, skeleton_solver::vector2 expected)
{
    EXPECT_NEAR(actual.x, expected.x, decimal_tolerance) << "basis.x";
    EXPECT_NEAR(actual.y, expected.y, decimal_tolerance) << "basis.y";
}

void expect_max_offset_near(std::optional<skeleton_solver::offset_time> actual, std::optional<double> expected)
{
    bool const is_either_absent = !actual.has_value() || !expected.has_value();
    if (is_either_absent)
    {
        EXPECT_EQ(actual.has_value(), expected.has_value());
        return;
    }
    bool const is_exact = *expected == 0 || std::isnan(*expected);
    if (is_exact)
    {
        EXPECT_TRUE(have_same_number("max_offset", "expected", actual->value, *expected));
        return;
    }
    EXPECT_NEAR(actual->value, *expected, stored_bound_tolerance);
}
}
