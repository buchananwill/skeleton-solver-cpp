#pragma once

#include "step_driver.h"

#include <optional>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <vector>

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_tests::detail
{
struct listed_case;

// The differences of the case's solve from its committed trace, or the fault that stopped the trace's read, in which
// case nothing is solved; no test failure. `also` sees every boundary of the solve.
[[nodiscard]] skeleton_solver_oracle::read_result<std::vector<std::string>>
find_listed_trace_result(listed_case const& listed, skeleton_solver_oracle::case_input const& input,
                         skeleton_solver::detail::step_observer const& also = {});
// The differences of the case's solve from its committed trace, or nothing and a test failure where no trace is read,
// in which case nothing is solved. `also` sees every boundary of the solve.
[[nodiscard]] std::optional<std::vector<std::string>>
find_listed_trace_differences(listed_case const& listed, skeleton_solver_oracle::case_input const& input,
                              skeleton_solver::detail::step_observer const& also = {});
}
