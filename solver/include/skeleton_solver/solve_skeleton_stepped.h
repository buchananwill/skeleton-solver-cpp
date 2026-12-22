#pragma once

#include "solve_options.h"
#include "stepped_solve_result.h"
#include "vector2.h"

#include <span>

namespace skeleton_solver
{
// `solve_skeleton` with a snapshot of the graph after initialisation and after every step; its `result` is the same bit
// for bit.
[[nodiscard]] stepped_solve_outcome solve_skeleton_stepped(std::span<vector2 const> outline,
                                                           solve_options const& options = {});
}
