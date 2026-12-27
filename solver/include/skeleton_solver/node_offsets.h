#pragma once

#include "geometry_error.h"
#include "graph.h"

#include <optional>
#include <variant>
#include <vector>

namespace skeleton_solver
{
struct solve_result;

using node_offsets = std::vector<std::optional<offset_time>>; // by node id; empty optional: no dating wall
using node_offsets_outcome = std::variant<node_offsets, geometry_error>;
using max_offset_outcome = std::variant<offset_time, geometry_error>;

// Each entry checks the floating-point environment, then `complete`, then the graph's shape, and stops at the first
// failure.

// computeNodeOffsets: an exterior node's time is +0, and an interior node's is its distance from its dating wall's
// line divided by that wall's weight, each simultaneous set of interior times taking one member's value.
[[nodiscard]] node_offsets_outcome compute_node_offsets(solve_result const& solved);
// computeMaxOffset: the largest present time by strict `>` from +0, so a NaN never wins.
[[nodiscard]] max_offset_outcome compute_max_offset(solve_result const& solved);
}
