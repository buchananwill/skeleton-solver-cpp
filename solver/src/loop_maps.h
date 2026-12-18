#pragma once

#include "skeleton_solver/canonical_polygon.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/loop_map.h"
#include "skeleton_solver/vector2.h"

#include <optional>
#include <span>
#include <vector>

// boundary-stage.ts, the loop table and buildLoopMap
namespace skeleton_solver::detail
{
enum class winding_reversal { kept, reversed };

[[nodiscard]] std::vector<loop> build_loop_table(std::span<std::vector<vector2> const> solved_loops);
// `index_remap` keeps at least one vertex, and `solved_count` is the number it keeps.
[[nodiscard]] loop_map build_loop_map(std::span<std::optional<canonical_vertex_index> const> index_remap,
                                      int solved_count, exterior_id start, winding_reversal reversal);
}
