#pragma once

#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"

#include <optional>
#include <span>

namespace skeleton_solver::detail
{
// The refusal of a single loop with no holes that upstream would solve: DIFF-02, DIFF-03 and DIFF-66.
[[nodiscard]] std::optional<refusal_kind> find_outline_refusal(std::span<vector2 const> outline,
                                                               perceptual_floor_length floor);
}
