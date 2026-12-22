#pragma once

#include "skeleton_solver/element_ids.h"

#include <span>
#include <vector>

// The unaccepted members that algorithm-complex-cases.ts filters out of a step's or a merge's edges.
namespace skeleton_solver::detail
{
struct solver_state;

// The ids of `members` that are not accepted, in the order given.
[[nodiscard]] std::vector<edge_id> find_unaccepted(solver_state const& state, std::span<edge_id const> members);
}
