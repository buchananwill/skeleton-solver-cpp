#pragma once

#include <skeleton_solver/stepped_solve_result.h>

#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <vector>

namespace skeleton_solver_oracle
{
// Every difference of the outcome from the record's, by bits and with a NaN equal to any NaN, and nothing where there
// is none. Each line names one place and the two values; a `detail` is no contract and is never compared.
[[nodiscard]] std::vector<std::string> find_outcome_differences(skeleton_solver::stepped_solve_outcome const& actual,
                                                                case_record const& expected);
}
