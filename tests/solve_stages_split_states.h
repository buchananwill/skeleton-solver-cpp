#pragma once

#include <skeleton_solver/element_ids.h>

namespace skeleton_solver
{
struct vector2;

namespace detail
{
struct solver_state;
}
}

namespace skeleton_solver_tests::detail
{
inline constexpr skeleton_solver::edge_id strike_instigator{4};
inline constexpr skeleton_solver::edge_id strike_from_end{5};
inline constexpr skeleton_solver::edge_id strike_to_end{6};
inline constexpr skeleton_solver::exterior_id strike_wall{1};

// The strip (0, 0), (0, 2), (8, 2), (8, 0), with no bisector.
[[nodiscard]] skeleton_solver::detail::solver_state make_strip_state();
// Vertical ends let the instigator strike anywhere strictly between x = 0 and x = 8 on the moving top wall.
[[nodiscard]] skeleton_solver::detail::solver_state make_strike_state(skeleton_solver::vector2 instigator_basis);
[[nodiscard]] skeleton_solver::detail::solver_state make_two_segment_strike_state();
[[nodiscard]] skeleton_solver::detail::solver_state make_refused_first_segment_state();
[[nodiscard]] skeleton_solver::detail::solver_state make_broken_strike_state(skeleton_solver::vector2 instigator_basis);
[[nodiscard]] skeleton_solver::detail::solver_state make_reversed_reach_state();
// The `from` end's link to its segment's `to` end, cut.
void break_from_end_link(skeleton_solver::detail::solver_state& state);
// The instigator made a neighbour of the first segment's `from`, so that the neighbour guard refuses that segment.
void refuse_first_segment(skeleton_solver::detail::solver_state& state);
[[nodiscard]] skeleton_solver::detail::solver_state make_l_split_state();
[[nodiscard]] skeleton_solver::detail::solver_state make_turned_l_state();
}
