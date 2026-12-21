#pragma once

#include "geometry_roles.h"
#include "skeleton_solver/element_ids.h"

// The readings of a wall's direction.
namespace skeleton_solver
{
struct graph;

namespace detail
{
[[nodiscard]] wall_basis get_wall_basis(graph const& solved, exterior_id wall);
// cross(d, e): the inward distance from the wall's line that the bisector gains per unit of its travel.
[[nodiscard]] double compute_rate_against_wall(graph const& solved, edge_id bisector, exterior_id wall);
}
}
