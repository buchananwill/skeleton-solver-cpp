#pragma once

#include <skeleton_solver/stepped_solve_result.h>

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_tests
{
[[nodiscard]] skeleton_solver::stepped_solve_outcome solve_case(skeleton_solver_oracle::case_input const& input);
}
