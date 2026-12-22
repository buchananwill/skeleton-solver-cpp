#pragma once

#include "skeleton_solver/element_ids.h"

#include <array>

namespace skeleton_solver::detail
{
struct ray_intersection;
struct solver_state;

// intersectRays over two edges' own rays, at the solve's lane and resolution.
[[nodiscard]] ray_intersection intersect_edge_rays(solver_state const& state, std::array<edge_id, 2> pair);
}
