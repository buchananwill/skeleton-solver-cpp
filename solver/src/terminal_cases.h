#pragma once

#include "skeleton_solver/element_ids.h"
#include "step_failure.h"

#include <array>
#include <optional>

// algorithm-termination-cases.ts: the two base cases of a step.
namespace skeleton_solver::detail
{
struct solver_state;

// handleInteriorEdgePair; no_pair_event where nothing terminates the pair, its snaps kept.
[[nodiscard]] std::optional<step_failure_kind> handle_pair(solver_state& state, std::array<edge_id, 2> pair);
// handleInteriorEdgeTriangle; no_triangle_event where nothing terminates the triangle, with nothing changed.
[[nodiscard]] std::optional<step_failure_kind> handle_triangle(solver_state& state, std::array<edge_id, 3> triangle);
}
