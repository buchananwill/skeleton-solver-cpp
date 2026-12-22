#pragma once

#include "skeleton_solver/solve_result.h"
#include "skeleton_solver/vector2.h"
#include "step_driver.h"

#include <span>

// solve-entry.ts solveSkeletonObserved: the one pipeline of the two public solves.
namespace skeleton_solver
{
struct solve_options;

namespace detail
{
// The observer reads the state in unit space at every step boundary; an empty one is never called.
[[nodiscard]] solve_outcome solve_observed(std::span<vector2 const> outline, solve_options options,
                                           step_observer const& observer);
}
}
