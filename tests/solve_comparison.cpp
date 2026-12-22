#include "solve_comparison.h"

#include "case_solve.h"
#include "solve_pipeline.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "trace_boundary_comparison.h"

#include <skeleton_solver/hole.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_result.h>

#include <cstddef>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/trace.h>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
struct trace_reading
{
    std::vector<std::string> differences;
    std::size_t boundaries_reached{};
};

void read_boundary(trace_reading& reading, skeleton_solver::detail::solver_state const& state,
                   std::span<skeleton_solver::detail::step_input const> inputs,
                   skeleton_solver_oracle::trace const& expected);
void compare_count(trace_reading& reading, std::string const& counted, std::size_t actual, std::size_t expected);
}

std::vector<std::string> find_trace_differences(skeleton_solver_oracle::case_input const& input,
                                                skeleton_solver_oracle::trace const& expected)
{
    detail::trace_reading reading;
    std::vector<skeleton_solver::hole> const holes = detail::list_case_holes(input);
    skeleton_solver::solve_outcome const outcome = skeleton_solver::detail::solve_observed(
        input.loops.front().vertices, detail::make_case_options(input, holes),
        [&reading, &expected](skeleton_solver::detail::solver_state const& state,
                              std::span<skeleton_solver::detail::step_input const> inputs,
                              std::span<skeleton_solver::detail::step_failure_kind const> /*failures*/) {
            detail::read_boundary(reading, state, inputs, expected);
        });
    if (std::holds_alternative<skeleton_solver::input_refusal>(outcome))
    {
        reading.differences.emplace_back("the solve was refused");
        return reading.differences;
    }
    auto const walls =
        static_cast<std::size_t>(std::get<skeleton_solver::solve_result>(outcome).graph.num_exterior_nodes);
    detail::compare_count(reading, "exterior count", walls, static_cast<std::size_t>(expected.num_exterior_edges));
    detail::compare_count(reading, "boundary count", reading.boundaries_reached, expected.boundaries.size());
    return reading.differences;
}

namespace detail
{
void read_boundary(trace_reading& reading, skeleton_solver::detail::solver_state const& state,
                   std::span<skeleton_solver::detail::step_input const> inputs,
                   skeleton_solver_oracle::trace const& expected)
{
    std::size_t const place = reading.boundaries_reached++;
    if (place >= expected.boundaries.size())
    {
        return;
    }
    for (std::string const& found : find_boundary_differences(state, inputs, expected.boundaries[place]))
    {
        reading.differences.push_back("boundary " + std::to_string(place) + ": " + found);
    }
}

void compare_count(trace_reading& reading, std::string const& counted, std::size_t actual, std::size_t expected)
{
    if (actual != expected)
    {
        reading.differences.push_back(counted + ": " + std::to_string(actual) + ", not " + std::to_string(expected));
    }
}
}
}
