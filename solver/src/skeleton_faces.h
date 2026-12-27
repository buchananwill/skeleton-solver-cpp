#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/geometry_error.h"

#include <variant>
#include <vector>

// strip-decomposition.ts's face walk.
namespace skeleton_solver
{
struct graph;

namespace detail
{
using face_trace = std::variant<std::vector<node_id>, geometry_error_kind>;

// traceFace: the nodes round `wall`'s face from the wall's source, or untraceable_face where the geometric fallback
// fails; `wall` is below `solved.num_exterior_nodes` and `solved` has passed check_graph_shape, so every index it holds
// is in range and the wall's edge has a target.
[[nodiscard]] face_trace trace_face(graph const& solved, exterior_id wall);
}
}
