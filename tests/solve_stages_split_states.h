#pragma once

#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

// The hand-written states of the split rows of skeleton.solve_stages. Every basis is the unit bisector's scaled by
// 1/sqrt(2) or written as small binary fractions, so that the products under test are exact.
namespace skeleton_solver_tests::detail
{
// The strike scene: the strip (0, 0), (0, 2), (8, 2), (8, 0), whose walls 0 to 3 have the bases (0, 1), (1, 0), (0, -1)
// and (-1, 0), with three bisectors, the instigator and the two ends of wall 1's one segment.
inline constexpr skeleton_solver::edge_id strike_instigator{4};
inline constexpr skeleton_solver::edge_id strike_from_end{5};
inline constexpr skeleton_solver::edge_id strike_to_end{6};
inline constexpr skeleton_solver::exterior_id strike_wall{1};

// The instigator leaves node 0 between walls 0 and 3; the segment's `from` end leaves node 1 and its `to` end node 2,
// each straight down, so a point on the wall's offset line between x = 0 and x = 8 is struck. The ring {5, 6} is linked
// and the instigator is not.
[[nodiscard]] skeleton_solver::detail::solver_state make_strike_state(skeleton_solver::vector2 instigator_basis);
// The strike scene with a second segment, from 7 to 8, whose ends stand where the first's do.
[[nodiscard]] skeleton_solver::detail::solver_state make_two_segment_strike_state();
// The strike scene whose instigator has the clockwise parent wall 3 and the basis (-0.25, 0.5), and whose `from` end
// leaves node 1 along (-0.5, -0.5): the instigator reaches wall 1's line only behind the wall's source.
[[nodiscard]] skeleton_solver::detail::solver_state make_reversed_reach_state();
// The strike scene's instigator, moved to a node that no wall starts: a secondary bisector, at (1, 0).
[[nodiscard]] skeleton_solver::edge_id add_secondary_instigator(skeleton_solver::detail::solver_state& state);
// A secondary bisector from a node 5e-7 below wall 1's source, which is within the 1e-6 floor of it, along (-1, 1e-9):
// nearly antiparallel to the wall, so its direct strike travels the forward ray's unmet infinity.
[[nodiscard]] skeleton_solver::edge_id add_instigator_beside_wall_source(skeleton_solver::detail::solver_state& state);
// The L's bisectors 6 to 11, one at each node and linked as one ring, each with the unit bisector's direction scaled by
// 1/sqrt(2) to (+-0.5, +-0.5).
[[nodiscard]] skeleton_solver::detail::solver_state make_l_split_state();
}
