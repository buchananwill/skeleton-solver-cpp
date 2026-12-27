#pragma once

#include "skeleton_solver/vector2.h"

#include <span>
#include <vector>

// unionOfTiles and stitchContours of strip-decomposition.ts.
namespace skeleton_solver::detail
{
// The boundary of tiles that meet vertex for vertex, by cancelling opposite directed segments, as closed contours of
// three or more vertices.
[[nodiscard]] std::vector<std::vector<vector2>> unite_tiles(std::span<std::vector<vector2> const> tiles);
}
