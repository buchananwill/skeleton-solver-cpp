#include "fp_guard.h"

#include "wall_queries.h"

#include "edge_queries.h"
#include "geometry_roles.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "vector_math.h"

namespace skeleton_solver::detail
{
wall_basis get_wall_basis(graph const& solved, exterior_id wall)
{
    return wall_basis{get_edge(solved, to_edge_id(wall)).basis};
}

double compute_rate_against_wall(graph const& solved, edge_id bisector, exterior_id wall)
{
    return cross(get_edge(solved, bisector).basis, get_wall_basis(solved, wall).value);
}
}

#include "fp_guard_end.h"
