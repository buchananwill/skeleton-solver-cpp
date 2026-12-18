#pragma once

#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"

#include <span>

// canonicalisation.ts
namespace skeleton_solver
{
struct canonical_polygon;

namespace detail
{
// Every pin is a vertex of the ring.
[[nodiscard]] canonical_polygon canonicalise_polygon(std::span<vector2 const> ring, noise_floor_length floor,
                                                     std::span<input_vertex_index const> pins);
}
}
