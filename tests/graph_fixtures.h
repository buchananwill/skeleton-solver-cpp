#pragma once

#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

namespace skeleton_solver_tests::detail
{
enum class culling { live, culled };

// A node with no edges and an interior edge with no parents, for tests that read neither.
[[nodiscard]] skeleton_solver::node make_node(skeleton_solver::vector2 position);
[[nodiscard]] skeleton_solver::interior_edge make_record(int id, culling state);
}
