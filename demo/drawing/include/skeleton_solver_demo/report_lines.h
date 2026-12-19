#pragma once

#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <string>

namespace skeleton_solver
{
struct diagnostic;
}

namespace skeleton_solver_demo
{
[[nodiscard]] std::string make_outcome_line(skeleton_solver::stepped_solve_outcome const& outcome);
[[nodiscard]] std::string make_diagnostic_line(std::size_t place, skeleton_solver::diagnostic const& reported);
}
