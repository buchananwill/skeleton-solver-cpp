#pragma once

#include "geometry_roles.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <optional>

namespace skeleton_solver::detail
{
struct bisection;
struct prepared_boundary;
struct solver_state;
}

// The hand-written scenes shared by the bisector rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
// A bisector born at the square's node 0 between walls 0 and 3.
[[nodiscard]] skeleton_solver::detail::bisection make_corner_bisection();
// An outline (0, 0), (0, 8), (10, 8), (10, 0), then a hole (4, 3), (6, 3), (6, 5), (4, 5).
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_wide_holed_boundary();
// Sets the bases of walls 0 and 3, the corner bisection's parents, and the resolution.
[[nodiscard]] skeleton_solver::detail::solver_state make_state_with_parent_bases(
    skeleton_solver::detail::solver_state scene, skeleton_solver::detail::clockwise_basis clockwise,
    skeleton_solver::detail::widdershins_basis widdershins, skeleton_solver::detail::sine_bar resolution);
// A hand-written basis is a decimal, so it is compared within a tolerance.
void expect_basis_near(skeleton_solver::vector2 actual, skeleton_solver::vector2 expected);
// Zero and NaN are compared exactly, as no rounding lies between them and the inputs.
void expect_max_offset_near(std::optional<skeleton_solver::offset_time> actual, std::optional<double> expected);
}
