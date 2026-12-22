#pragma once

#include <skeleton_solver/hole.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/vector2.h>

#include <concepts>
#include <skeleton_solver_oracle/case_record.h>
#include <span>
#include <vector>

// An oracle case's input as a call of the library takes it.
namespace skeleton_solver_tests::detail
{
[[nodiscard]] std::span<double const> view_weights(skeleton_solver_oracle::case_loop const& given);
[[nodiscard]] std::vector<skeleton_solver::hole> list_case_holes(skeleton_solver_oracle::case_input const& input);
// The options view the input's weights and `holes`, which outlive them.
[[nodiscard]] skeleton_solver::solve_options make_case_options(skeleton_solver_oracle::case_input const& input,
                                                               std::span<skeleton_solver::hole const> holes);

// The call's answer for the case's outline and options, which view the input and a list of holes that lives for the
// call.
template <typename Call>
    requires std::invocable<Call, std::span<skeleton_solver::vector2 const>, skeleton_solver::solve_options>
[[nodiscard]] auto call_with_case_input(skeleton_solver_oracle::case_input const& input, Call call)
{
    std::vector<skeleton_solver::hole> const holes = list_case_holes(input);
    return call(std::span<skeleton_solver::vector2 const>{input.loops.front().vertices},
                make_case_options(input, holes));
}
}
