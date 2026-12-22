#pragma once

#include <skeleton_solver/strong_value.h>

namespace skeleton_solver
{
struct vector2;

namespace detail
{
struct solver_state;
}
}

// The hand-written states of the pricing and memo rows of skeleton.solve_stages. In each the pair is bisector 4 and
// bisector 5 or the one named, on the square unless said.
namespace skeleton_solver_tests::detail
{
using wall_zero_weight = skeleton_solver::strong_value<struct wall_zero_weight_tag, double>;
using wall_one_weight = skeleton_solver::strong_value<struct wall_one_weight_tag, double>;
using wall_two_weight = skeleton_solver::strong_value<struct wall_two_weight_tag, double>;

// The weights of the square's walls 0, 1 and 2, each 1 where a row leaves it out.
struct wall_weights
{
    wall_zero_weight wall_zero{1.0};
    wall_one_weight wall_one{1.0};
    wall_two_weight wall_two{1.0};
};

void set_wall_weights(skeleton_solver::detail::solver_state& state, wall_weights weights);

// 4 at node 0 between walls 0 and 3, and 5 at node 1 between walls 1 and 0.
[[nodiscard]] skeleton_solver::detail::solver_state make_corner_pair_state(skeleton_solver::vector2 instigator_basis,
                                                                           skeleton_solver::vector2 target_basis);
// The corner pair with bases (0.5, 0.5) and (0.5, -0.5), unlinked: both rays meet at (1, 1).
[[nodiscard]] skeleton_solver::detail::solver_state make_crossing_state();
// The same bisectors with the second's basis turned away, (-0.5, 0.5), so that its ray diverges from the first's.
[[nodiscard]] skeleton_solver::detail::solver_state make_diverging_state();
// 4 at node 0 with basis (-0.5, 0.5) and 5 at node 1 with basis (-0.5, -0.5) against wall 3: both arrive at -1.
[[nodiscard]] skeleton_solver::detail::solver_state make_negative_pair_state();
// 4 at node 0 and 5 at node 2, both with basis (0.5, 0.5): one line.
[[nodiscard]] skeleton_solver::detail::solver_state make_collinear_state();
// 4 at node 1 with basis (1, 0) and 5 at a node added at (4, 2) with basis (-1, 0) against wall 2: head-on.
[[nodiscard]] skeleton_solver::detail::solver_state make_head_on_state();
// The head-on state with wall 2 turned to run the way wall 0 does and 5 given the basis, so that the rate of 4 is 1 and
// the rate of 5 is the basis's x.
[[nodiscard]] skeleton_solver::detail::solver_state make_turned_wall_state(skeleton_solver::vector2 target_basis);
// The turned-wall state with the basis (-2, 0) and wall 2 at weight 2: the rates 1 and -2 cancel through the weights.
[[nodiscard]] skeleton_solver::detail::solver_state make_weighted_cancelling_state();
// The turned-wall state with the basis (-1, 0) and wall 0 at 1 - 2^-51, so that the rates 1 and -1 combine through
// the weights to 2^-50 when wall 2 is at 1 + 2^-51: exactly the rounding bound of that sum.
[[nodiscard]] skeleton_solver::detail::solver_state make_bound_state(wall_two_weight second_weight);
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
