#pragma once

#include <skeleton_solver/stepped_solve_result.h>

#include <string>
#include <vector>

namespace skeleton_solver_tests
{
// One entry for each count, id, flag and number of the outcome, a number as its bits, and none for a `detail`, which is
// no contract: two outcomes give equal lists exactly when they are the same by bits.
[[nodiscard]] std::vector<std::string> list_outcome_bits(skeleton_solver::stepped_solve_outcome const& outcome);
}
