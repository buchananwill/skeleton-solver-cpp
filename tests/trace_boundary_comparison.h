#pragma once

#include "step_input.h"

#include <span>
#include <string>
#include <vector>

namespace skeleton_solver::detail
{
struct solver_state;
}

namespace skeleton_solver_oracle
{
struct boundary;
}

namespace skeleton_solver_tests::detail
{
// One line for each difference of the state and the inputs still to run from a trace's boundary: by bits, with a NaN
// equal to any NaN. A token standing in a link slot is a difference, as a trace cannot say one.
[[nodiscard]] std::vector<std::string>
find_boundary_differences(skeleton_solver::detail::solver_state const& state,
                          std::span<skeleton_solver::detail::step_input const> inputs,
                          skeleton_solver_oracle::boundary const& expected);
}
