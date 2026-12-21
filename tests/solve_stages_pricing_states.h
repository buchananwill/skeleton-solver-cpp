#pragma once

#include <skeleton_solver/vector2.h>

namespace skeleton_solver::detail
{
struct solver_state;
}

// The hand-written states of the pricing and memo rows of skeleton.solve_stages. In each the pair is bisector 4 and
// bisector 5 or the one named, on the square unless said.
namespace skeleton_solver_tests::detail
{
// 4 at node 0 between walls 0 and 3, and 5 at node 1 between walls 1 and 0.
[[nodiscard]] skeleton_solver::detail::solver_state make_corner_pair_state(skeleton_solver::vector2 instigator_basis,
                                                                           skeleton_solver::vector2 target_basis);
// 4 at node 0 with basis (-0.5, 0.5) and 5 at node 1 with basis (-0.5, -0.5) against wall 3: both arrive at -1.
[[nodiscard]] skeleton_solver::detail::solver_state make_negative_pair_state();
// 4 at node 0 and 5 at node 2, both with basis (0.5, 0.5): one line.
[[nodiscard]] skeleton_solver::detail::solver_state make_collinear_state();
// 4 at node 1 with basis (1, 0) and 5 at a node added at (4, 2) with basis (-1, 0) against wall 2: head-on.
[[nodiscard]] skeleton_solver::detail::solver_state make_head_on_state();
// 4 at node 1 with basis (1, 0) and 5 at node 2 with basis (-1, 0), both against wall 0: head-on, their rates opposed.
[[nodiscard]] skeleton_solver::detail::solver_state make_cancelling_state();
// 4 at node 0 with basis (0, 0.5) and 5 at node 2 with basis (-0.5, 0), each parallel to its own wall: both rates zero.
[[nodiscard]] skeleton_solver::detail::solver_state make_zero_rate_state();
// The strip (0, 0), (0, 2), (8, 2), (8, 0): the reflex primary 4 at node 0 with its clockwise parent wall 3, and the
// ring 5, 6, 7 at nodes 1, 2 and 3. The pair 4 and 6 strikes wall 2 then wall 1.
[[nodiscard]] skeleton_solver::detail::solver_state make_double_strike_state();
// The same with the link of 5 to 6 cut, so that wall 1's one segment is broken.
[[nodiscard]] skeleton_solver::detail::solver_state make_broken_double_strike_state();
}
