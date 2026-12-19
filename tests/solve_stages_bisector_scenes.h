#pragma once

#include "bisection.h"
#include "boundary.h"

#include <skeleton_solver/graph.h>

#include <optional>

// The hand-written scenes shared by the bisector rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
// The component of a unit vector along a diagonal, as the unit-length bases of a right-angled corner have it.
inline constexpr double diagonal_unit = 0.7071067811865476;

// A bisector born at the square's node 0 between walls 0 and 3.
[[nodiscard]] skeleton_solver::detail::bisection make_corner_bisection();
// An outline (0, 0), (0, 8), (10, 8), (10, 0), then a hole (4, 3), (6, 3), (6, 5), (4, 5): loops 0..3 and 4..7.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_wide_holed_boundary();
// A stored bound is a root and a product, so it is compared within 1e-12; none is none.
void expect_max_offset_near(std::optional<skeleton_solver::offset_time> actual, std::optional<double> expected);
}
