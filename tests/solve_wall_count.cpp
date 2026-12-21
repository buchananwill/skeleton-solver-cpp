#include "solve_wall_count.h"

#include <skeleton_solver/graph.h>

#include <cstddef>

namespace skeleton_solver_tests::detail
{
std::size_t count_walls(skeleton_solver::graph const& solved)
{
    return static_cast<std::size_t>(solved.num_exterior_nodes);
}
}
