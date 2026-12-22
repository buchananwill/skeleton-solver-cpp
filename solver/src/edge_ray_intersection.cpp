#include "fp_guard.h"

#include "edge_ray_intersection.h"

#include "edge_queries.h"
#include "ray.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "solver_state.h"

#include <array>

namespace skeleton_solver::detail
{
ray_intersection intersect_edge_rays(solver_state const& state, std::array<edge_id, 2> pair)
{
    ray const first = make_edge_ray(state.graph, pair[0]);
    ray const second = make_edge_ray(state.graph, pair[1]);
    return intersect_rays(first, second, state.tolerances.lane, state.tolerances.resolution);
}
}

#include "fp_guard_end.h"
