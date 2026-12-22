#pragma once

#include <string>
#include <vector>

namespace skeleton_solver
{
struct stepped_solve_result;
}

namespace skeleton_solver_tests::detail
{
// One line for each double of the result and its snapshots that is NaN, infinite or -0 (scope 47, DIFF-70).
[[nodiscard]] std::vector<std::string> find_unsettled_doubles(skeleton_solver::stepped_solve_result const& solved);
}
