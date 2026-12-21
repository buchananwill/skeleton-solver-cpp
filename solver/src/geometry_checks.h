#pragma once

#include "skeleton_solver/geometry_error.h"
#include "skeleton_solver/graph.h"

#include <optional>

// The checks every geometry entry makes before it reads a caller's result (requireProjectableResult and the offset
// guards of offset-projection.ts and strip-decomposition.ts).
namespace skeleton_solver
{
struct solve_result;

namespace detail
{
// The environment, then `complete`.
[[nodiscard]] std::optional<geometry_error> check_projectable(solve_result const& solved);
[[nodiscard]] std::optional<geometry_error> check_offset(offset_time offset);
// Refuses as malformed_result an index or count out of range, an edge count other than the exterior nodes plus the
// interior records, an interior record whose edge id is not its slot past the exterior nodes, and a position, weight,
// basis component or maximum offset that is not finite; it never reads the loop table.
[[nodiscard]] std::optional<geometry_error> check_graph_shape(graph const& solved);
// Whether the loops, in any order, cover each exterior id exactly once; a count outside zero to the node count gives
// false before anything is allocated, so it needs no check_graph_shape first.
[[nodiscard]] bool do_loops_tile(graph const& solved);
}
}
