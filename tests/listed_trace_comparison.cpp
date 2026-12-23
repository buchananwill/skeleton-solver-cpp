#include "listed_trace_comparison.h"

#include "corpus_read.h"
#include "solve_case_list.h"
#include "solve_comparison.h"
#include "step_driver.h"

#include <optional>
#include <skeleton_solver_oracle/trace.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
std::optional<std::vector<std::string>>
find_listed_trace_differences(listed_case const& listed, skeleton_solver_oracle::case_input const& input,
                              skeleton_solver::detail::step_observer const& also)
{
    std::optional<skeleton_solver_oracle::trace> const trace =
        read_parsed(listed.trace.value, skeleton_solver_oracle::read_trace);
    if (!trace)
    {
        return std::nullopt;
    }
    return find_trace_differences(input, *trace, also);
}
}
