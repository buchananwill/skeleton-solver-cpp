#pragma once

#include "arrival.h"

// The arrival values of the arrival rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
[[nodiscard]] skeleton_solver::detail::arrival make_arrival(double distance, double weight);
void expect_same_arrival(skeleton_solver::detail::arrival actual, skeleton_solver::detail::arrival expected);
}
