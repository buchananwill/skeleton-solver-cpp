#pragma once

#include <skeleton_solver/stepped_solve_result.h>

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_tests::detail
{
// A test failure where solving the input again does not give the first solve's bits, a `detail` sentence aside.
void expect_identical_second_solve(skeleton_solver_oracle::case_input const& input,
                                   skeleton_solver::stepped_solve_outcome const& first);
}
