#pragma once

#include "step_driver.h"

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_tests::detail
{
struct listed_case;

// The differences of the case's solve from its committed trace, or nothing and a test failure where no trace is read,
// in which case nothing is solved. `also` sees every boundary of the solve.
[[nodiscard]] std::optional<std::vector<std::string>>
find_listed_trace_differences(listed_case const& listed, skeleton_solver_oracle::case_input const& input,
                              skeleton_solver::detail::step_observer const& also = {});
}
