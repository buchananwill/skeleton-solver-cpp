#pragma once

#include "canonical_polygon.h"
#include "floor_lengths.h"
#include "input_refusal.h"
#include "vector2.h"

#include <optional>
#include <span>
#include <variant>

namespace skeleton_solver
{
using canonicalise_outcome = std::variant<canonical_polygon, input_refusal>;

// The polygon's vertices are in unit space.
[[nodiscard]] canonicalise_outcome canonicalise_for_solve(std::span<vector2 const> vertices,
                                                          std::span<double const> weights = {},
                                                          std::optional<perceptual_floor_length> perceptual_floor = {});
}
