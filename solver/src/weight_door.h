#pragma once

#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"

#include <span>
#include <variant>
#include <vector>

// boundary-stage.ts, the weight door
namespace skeleton_solver::detail
{
// One loop as the caller gave it; its index is 0 for the outline and k + 1 for hole k.
struct caller_loop
{
    std::span<vector2 const> vertices;
    std::span<double const> weights; // empty: all ones
    loop_index loop;
};

// Each loop's weights divided by the slowest of every loop.
using divided_weights = std::vector<std::vector<double>>;
using door_outcome = std::variant<divided_weights, input_refusal>;

// `unit_loops` and `caller_loops` hold the same loops in the same order.
[[nodiscard]] door_outcome pass_weight_door(std::span<std::vector<vector2> const> unit_loops,
                                            std::span<caller_loop const> caller_loops, perceptual_floor_length floor);
// weightChangeVertexIndices: the vertices canonicalisation may not remove.
[[nodiscard]] std::vector<input_vertex_index> find_weight_change_vertices(std::span<double const> weights);
}
