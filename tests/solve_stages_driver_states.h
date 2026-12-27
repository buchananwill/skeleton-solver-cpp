#pragma once

#include "solve_stages_merge_states.h"

#include <vector>

namespace skeleton_solver::detail
{
struct failure_source;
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
// The square (0, 0) to (10, 10) with a diamond hole round (3, 5), whose left corner's bisector 15 strikes wall 0 first.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_diamond_hole_boundary();
// The holed boundary's hole, bisectors 12 to 15, read as two rings of two: {12, 13} and {14, 15}.
[[nodiscard]] std::vector<ring_numbers> make_hole_of_two_rings();
// Links each of `rings` as one ring, in the order given.
void link_rings(skeleton_solver::detail::solver_state& state, std::vector<ring_numbers> const& rings);
// The square with a planted split of its wall 2 by bisector 4 and bisector 7 accepted by hand, so that the layer's
// children are one of 7's side alone, holding one bisector, and one of 5, 6 and the other birth.
[[nodiscard]] skeleton_solver::detail::solver_state make_lone_child_state();
[[nodiscard]] std::vector<std::vector<int>>
list_step_inputs(std::vector<skeleton_solver::detail::step_input> const& inputs);
[[nodiscard]] std::vector<std::vector<int>>
list_failure_sources(std::vector<skeleton_solver::detail::failure_source> const& sources);
[[nodiscard]] std::vector<int> list_accepted_walls(skeleton_solver::detail::solver_state const& state);
}
