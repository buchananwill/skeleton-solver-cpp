#pragma once

#include <vector>

namespace skeleton_solver::detail
{
struct prepared_boundary;
struct solver_state;
struct step_input;
}

// The step inputs and states that stage rows of more than one file build.
namespace skeleton_solver_tests::detail
{
[[nodiscard]] skeleton_solver::detail::step_input make_step_input(std::vector<int> const& numbers);
// The boundary's state with its first bisectors born.
[[nodiscard]] skeleton_solver::detail::solver_state
make_initialised_state(skeleton_solver::detail::prepared_boundary const& prepared);
}
