#pragma once

#include "solve_options.h"
#include "solve_result.h"
#include "vector2.h"

#include <span>

namespace skeleton_solver
{
// The straight skeleton in the caller's space: a solve that could not finish, as a holed one cannot yet, has `complete`
// false.
[[nodiscard]] solve_outcome solve_skeleton(std::span<vector2 const> outline, solve_options const& options = {});
}
