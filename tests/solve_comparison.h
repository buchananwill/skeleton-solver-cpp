#pragma once

#include "step_driver.h"

#include <string>
#include <vector>

namespace skeleton_solver_oracle
{
struct case_input;
struct trace;
}

namespace skeleton_solver_tests
{
// One line for each difference of the case's solve from its trace at every step boundary, and none where they agree.
// `also`, where given, sees every boundary of the same solve.
[[nodiscard]] std::vector<std::string> find_trace_differences(skeleton_solver_oracle::case_input const& input,
                                                              skeleton_solver_oracle::trace const& expected,
                                                              skeleton_solver::detail::step_observer const& also = {});
}
