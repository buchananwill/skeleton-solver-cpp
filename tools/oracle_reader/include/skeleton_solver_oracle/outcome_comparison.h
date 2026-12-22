#pragma once

#include <skeleton_solver/stepped_solve_result.h>

#include <string>
#include <vector>

namespace skeleton_solver_oracle
{
struct case_record;

// One line, naming a place and its two values, for each difference of the outcome from the record's by bits, with a NaN
// equal to any NaN, a recorded -0 component read as +0 and a recorded max_offset of inf as absent (DIFF-70), and never
// of a `detail`, which is no contract.
[[nodiscard]] std::vector<std::string> find_outcome_differences(skeleton_solver::stepped_solve_outcome const& actual,
                                                                case_record const& expected);
}
