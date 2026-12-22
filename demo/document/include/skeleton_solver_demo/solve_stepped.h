#pragma once

#include <skeleton_solver/stepped_solve_result.h>

namespace skeleton_solver_demo
{
struct solve_input;

[[nodiscard]] skeleton_solver::stepped_solve_outcome solve_stepped(solve_input const& input);
}
