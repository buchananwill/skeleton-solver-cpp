#pragma once

#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"
#include "weight_door.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver
{
struct hole;
struct solve_options;

namespace detail
{
// Of loops and of vertices (DIFF-05).
inline constexpr std::size_t max_input_vertices = std::size_t{1} << 20;

[[nodiscard]] bool is_within_input_bounds(std::span<vector2 const> outline, std::span<hole const> holes);
[[nodiscard]] std::vector<caller_loop> list_caller_loops(std::span<vector2 const> outline, solve_options options);
// The first loop with too few vertices or a non-finite one.
[[nodiscard]] std::optional<input_refusal> find_unsolvable_loop_refusal(std::span<caller_loop const> caller_loops);
}
}
