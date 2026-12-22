#pragma once

#include <skeleton_solver/hole.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <span>
#include <vector>

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_tests
{
// The stepped solve of an oracle case's input.
[[nodiscard]] skeleton_solver::stepped_solve_outcome solve_case(skeleton_solver_oracle::case_input const& input);

namespace detail
{
[[nodiscard]] std::vector<skeleton_solver::hole> list_case_holes(skeleton_solver_oracle::case_input const& input);
// The options view the input's weights and `holes`, which outlive them.
[[nodiscard]] skeleton_solver::solve_options make_case_options(skeleton_solver_oracle::case_input const& input,
                                                               std::span<skeleton_solver::hole const> holes);
}
}
