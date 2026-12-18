#pragma once

#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/vector2.h"

#include <span>
#include <vector>

// normalisation.ts
namespace skeleton_solver::detail
{
// makeSkeletonNormalisation over the loops concatenated.
[[nodiscard]] normalisation make_normalisation(std::span<std::span<vector2 const> const> loops);
[[nodiscard]] std::vector<vector2> normalise_ring(std::span<vector2 const> ring, normalisation across);
}
