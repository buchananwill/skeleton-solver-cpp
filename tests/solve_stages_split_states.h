#pragma once

#include "geometry_roles.h"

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

// Vertical ends let the instigator strike anywhere strictly between x = 0 and x = 8 on the moving top wall.
[[nodiscard]] skeleton_solver::detail::solver_state make_strike_state(skeleton_solver::vector2 instigator_basis);
[[nodiscard]] skeleton_solver::detail::solver_state make_two_segment_strike_state();
[[nodiscard]] skeleton_solver::detail::solver_state make_refused_first_segment_state();
[[nodiscard]] skeleton_solver::detail::solver_state make_broken_strike_state(skeleton_solver::vector2 instigator_basis);
[[nodiscard]] skeleton_solver::detail::solver_state make_reversed_reach_state();
[[nodiscard]] skeleton_solver::edge_id add_secondary_instigator(skeleton_solver::detail::solver_state& state,
                                                                skeleton_solver::detail::ray_source source,
                                                                skeleton_solver::detail::ray_basis basis);
[[nodiscard]] skeleton_solver::detail::solver_state make_l_split_state();
[[nodiscard]] skeleton_solver::detail::solver_state make_turned_l_state();
}
