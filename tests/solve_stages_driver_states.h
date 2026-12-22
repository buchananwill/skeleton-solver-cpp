#pragma once

#include "solver_state.h"

#include <vector>

namespace skeleton_solver::detail
{
struct prepared_boundary;
struct step_input;
}

// The states and reads of the driver rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
// The outline (0, 0), (0, 2), (4, 2), (4, 0): its first layer is a collapse at each end, at time 1.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_rectangle_boundary();
// The outline (0, 0), (0, 3), (4, 0), whose incentre is (1, 1).
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_triangle_boundary();
// The boundary's state with its first bisectors born.
[[nodiscard]] skeleton_solver::detail::solver_state
make_initialised_state(skeleton_solver::detail::prepared_boundary const& prepared);
[[nodiscard]] std::vector<std::vector<int>>
list_step_inputs(std::vector<skeleton_solver::detail::step_input> const& inputs);
[[nodiscard]] std::vector<int> list_accepted_walls(skeleton_solver::detail::solver_state const& state);
}
