#pragma once

#include "geometry_roles.h"
#include "skeleton_solver/element_ids.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <vector>

// solver-context.ts: validateSplitReachesEdge and vertexAtOffset.
namespace skeleton_solver
{
struct graph;
struct vector2;

namespace detail
{
struct arrival;
struct solver_state;
struct wavefront_segment;

// vertexAtOffset: the wavefront vertex on `bisector` at a perpendicular distance, not a time, from the wall of `wall`.
[[nodiscard]] vector2 make_vertex_at_offset(graph const& solved, edge_id bisector, wall_basis wall,
                                            perpendicular_distance offset);
// validateSplitReachesEdge: the segments of `wall`, in ascending `from`, that `instigator` strikes at `at`.
[[nodiscard]] step_result<std::vector<wavefront_segment>>
find_validating_segments(solver_state const& state, instigator_id instigator, exterior_id wall, arrival at);
}
}
