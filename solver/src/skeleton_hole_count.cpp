#include "fp_guard.h"

#include "skeleton_solver/skeleton_hole_count.h"

#include "skeleton_solver/graph.h"

#include <cstddef>

namespace skeleton_solver
{
std::size_t count_skeleton_holes(graph const& solved)
{
    return solved.loops.empty() ? 0 : solved.loops.size() - 1;
}
}

#include "fp_guard_end.h"
