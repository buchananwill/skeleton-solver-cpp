#pragma once

#include "step_driver.h"

#include <skeleton_solver/solve_result.h>

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_tests::detail
{
// The case's solve through the production pipeline, its step boundaries read by `observer`.
[[nodiscard]] skeleton_solver::solve_outcome observe_case(skeleton_solver_oracle::case_input const& input,
                                                          skeleton_solver::detail::step_observer const& observer);
}
