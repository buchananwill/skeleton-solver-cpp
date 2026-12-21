#pragma once

#include "skeleton_solver/element_ids.h"

// The readings of a wall's direction.
namespace skeleton_solver
{
struct graph;

namespace detail
{
// cross(d, e): the inward distance from the wall's line that the bisector gains per unit of its travel.
[[nodiscard]] double compute_rate_against_wall(graph const& solved, edge_id bisector, exterior_id wall);
}
}
