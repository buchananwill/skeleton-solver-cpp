#pragma once

#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"

#include <cstddef>
#include <span>

namespace skeleton_solver::detail
{
struct segment;

using ring_size = strong_value<struct ring_size_tag, std::size_t>;

inline constexpr std::size_t minimum_ring_size = 3;

[[nodiscard]] std::size_t get_previous_index(std::size_t index, ring_size count); // around a ring
[[nodiscard]] std::size_t get_next_index(std::size_t index, ring_size count);     // around a ring
// Edge `index` runs from vertex `index` to the next.
[[nodiscard]] segment get_ring_edge(std::span<vector2 const> ring, std::size_t index);
}
