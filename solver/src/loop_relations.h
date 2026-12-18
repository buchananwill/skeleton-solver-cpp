#pragma once

#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"

#include <optional>
#include <span>
#include <vector>

// skeleton-loops.ts
namespace skeleton_solver::detail
{
// In the order find_loop_conflict looks for them.
enum class loop_conflict_kind {
    self_crossing,
    degenerate_hole,
    crossing,
    contact,
    hole_outside_outline,
    hole_inside_hole,
};

struct loop_conflict
{
    loop_conflict_kind kind{};
    std::vector<loop_index> loops;
    std::vector<input_edge_index> edges; // loop-local, one per entry of `loops` for the kinds that name edges
};

// Loop 0 is the outline and each later loop a hole.
[[nodiscard]] std::optional<loop_conflict> find_loop_conflict(std::span<std::vector<vector2> const> loops,
                                                              perceptual_floor_length floor);
// isDegenerateHole
[[nodiscard]] bool is_degenerate_ring(std::span<vector2 const> ring, perceptual_floor_length floor);
}
