#pragma once

#include <vector>

namespace skeleton_solver::detail
{
struct prepared_boundary;
struct solver_state;
struct step_input;
}

// The states and reads of the driver rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
// The outline (0, 0), (0, 2), (4, 2), (4, 0): its first layer is a collapse at each end, at time 1.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_rectangle_boundary();
// The outline (0, 0), (0, 3), (4, 0), whose incentre is (1, 1).
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_triangle_boundary();
// A notch in the top of an 8 by 4 rectangle, whose reflex bisector is 10.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_notched_boundary();
// The square with a planted split of its wall 2 by bisector 4 and bisector 7 accepted by hand, so that the layer's
// children are one of 7's side alone, holding one bisector, and one of 5, 6 and the other birth.
[[nodiscard]] skeleton_solver::detail::solver_state make_lone_child_state();
[[nodiscard]] std::vector<std::vector<int>>
list_step_inputs(std::vector<skeleton_solver::detail::step_input> const& inputs);
[[nodiscard]] std::vector<int> list_accepted_walls(skeleton_solver::detail::solver_state const& state);
}
