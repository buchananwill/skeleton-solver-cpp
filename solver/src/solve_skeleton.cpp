#include "fp_guard.h"

#include "skeleton_solver/solve_skeleton.h"

#include "skeleton_solver/solve_options.h"
#include "skeleton_solver/solve_result.h"
#include "skeleton_solver/vector2.h"
#include "solve_pipeline.h"

#include <span>

namespace skeleton_solver
{
solve_outcome solve_skeleton(std::span<vector2 const> outline, solve_options const& options)
{
    return detail::solve_observed(outline, options, {});
}
}

#include "fp_guard_end.h"
