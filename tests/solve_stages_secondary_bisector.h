#pragma once

#include "geometry_roles.h"

#include <skeleton_solver/element_ids.h>

namespace skeleton_solver::detail
{
struct solver_state;
}

namespace skeleton_solver_tests::detail
{
// A bisector from a node added at `source`, so a secondary one, with wall 0 its clockwise parent and wall 3 its other.
[[nodiscard]] skeleton_solver::edge_id add_secondary_bisector(skeleton_solver::detail::solver_state& state,
                                                              skeleton_solver::detail::ray_source source,
                                                              skeleton_solver::detail::ray_basis basis);
}
