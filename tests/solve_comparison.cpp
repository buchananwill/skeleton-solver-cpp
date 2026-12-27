#include "solve_comparison.h"

#include "case_observation.h"
#include "solve_wall_count.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "trace_boundary_comparison.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_result.h>

#include <cstddef>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/trace.h>
#include <skeleton_solver_oracle/value_comparison.h>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_oracle::detail::compare_value;
using skeleton_solver_oracle::detail::difference_place;

struct trace_comparison
{
    std::vector<std::string> differences;
    std::size_t boundaries_reached{};
};

void add_boundary_differences(trace_comparison& comparison, skeleton_solver::detail::solver_state const& state,
                              std::span<skeleton_solver::detail::step_input const> inputs,
                              skeleton_solver_oracle::trace const& expected);
}

std::vector<std::string> find_trace_differences(skeleton_solver_oracle::case_input const& input,
                                                skeleton_solver_oracle::trace const& expected,
                                                skeleton_solver::detail::step_observer const& also)
{
    detail::trace_comparison comparison;
    skeleton_solver::detail::step_observer const observer =
        [&comparison, &expected, &also](skeleton_solver::detail::solver_state const& state,
                                        std::span<skeleton_solver::detail::step_input const> inputs,
                                        std::span<skeleton_solver::detail::step_failure_kind const> failures,
                                        std::span<skeleton_solver::detail::failure_source const> sources) {
            detail::add_boundary_differences(comparison, state, inputs, expected);
            if (also)
            {
                also(state, inputs, failures, sources);
            }
        };
    skeleton_solver::solve_outcome const outcome = detail::observe_case(input, observer);
    if (std::holds_alternative<skeleton_solver::input_refusal>(outcome))
    {
        comparison.differences.emplace_back("the solve was refused");
        return comparison.differences;
    }
    detail::compare_value(comparison.differences, detail::difference_place{"exterior count"},
                          detail::count_walls(std::get<skeleton_solver::solve_result>(outcome).graph),
                          static_cast<std::size_t>(expected.num_exterior_edges));
    detail::compare_value(comparison.differences, detail::difference_place{"boundary count"},
                          comparison.boundaries_reached, expected.boundaries.size());
    return comparison.differences;
}

namespace detail
{
void add_boundary_differences(trace_comparison& comparison, skeleton_solver::detail::solver_state const& state,
                              std::span<skeleton_solver::detail::step_input const> inputs,
                              skeleton_solver_oracle::trace const& expected)
{
    std::size_t const index = comparison.boundaries_reached++;
    if (index >= expected.boundaries.size())
    {
        return;
    }
    for (std::string const& found : find_boundary_differences(state, inputs, expected.boundaries[index]))
    {
        comparison.differences.push_back("boundary " + std::to_string(index) + ": " + found);
    }
}
}
}
