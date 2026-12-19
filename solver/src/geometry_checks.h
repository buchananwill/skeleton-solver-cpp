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
[[nodiscard]] std::optional<geometry_error> check_graph_shape(graph const& solved);
// Whether the loops cover each exterior id exactly once.
[[nodiscard]] bool do_loops_tile(graph const& solved);
[[nodiscard]] geometry_error make_geometry_error(geometry_error_kind kind); // its one fixed sentence
}
}
