#include "listed_trace_comparison.h"

#include "corpus_read.h"
#include "expect_read.h"
#include "solve_case_list.h"
#include "solve_comparison.h"
#include "step_driver.h"

#include <optional>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/trace.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
skeleton_solver_oracle::read_result<std::vector<std::string>>
find_listed_trace_result(listed_case const& listed, skeleton_solver_oracle::case_input const& input,
                         skeleton_solver::detail::step_observer const& also)
{
    skeleton_solver_oracle::read_result<skeleton_solver_oracle::trace> const trace =
        read_parsed_result(listed.trace.value, skeleton_solver_oracle::read_trace);
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(trace))
    {
        return std::get<skeleton_solver_oracle::read_failure>(trace);
    }
    return find_trace_differences(input, std::get<skeleton_solver_oracle::trace>(trace), also);
}

std::optional<std::vector<std::string>>
find_listed_trace_differences(listed_case const& listed, skeleton_solver_oracle::case_input const& input,
                              skeleton_solver::detail::step_observer const& also)
{
    return expect_read(find_listed_trace_result(listed, input, also));
}
}
