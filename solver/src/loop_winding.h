#pragma once

#include "boundary_settings.h"
#include "loop_maps.h"
#include "skeleton_solver/canonical_polygon.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"

#include <cstddef>
#include <optional>
#include <span>
#include <variant>
#include <vector>

// boundary-stage.ts, canonicalisation and winding
namespace skeleton_solver::detail
{
enum class loop_set { single, holed };

// How the caller's loop became its wound ring.
struct wound_loop
{
    std::vector<double> weights;
    std::vector<std::optional<canonical_vertex_index>> index_remap; // before any reversal
    winding_reversal reversal{};
};

struct wound_loops
{
    std::vector<std::vector<vector2>> rings; // the outline clockwise, each hole widdershins
    std::vector<wound_loop> loops;           // one per ring
    std::vector<diagnostic> diagnostics;
};

using wound_outcome = std::variant<wound_loops, input_refusal>;

[[nodiscard]] loop_set find_loop_set(std::size_t loop_count);
// Canonicalises each loop, then winds it.
[[nodiscard]] wound_outcome wind_loops(std::span<std::vector<vector2> const> unit_loops,
                                       std::span<std::vector<double> const> door_weights, boundary_settings settings);
}
