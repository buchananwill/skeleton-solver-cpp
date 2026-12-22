#pragma once

#include "layer_births.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"
#include "step_input.h"

#include <span>
#include <vector>

// algorithm-complex-cases.ts: orderChildren and childrenOfOneRing.
namespace skeleton_solver::detail
{
struct solver_state;

using child_group = strong_value<struct child_group_tag, std::vector<edge_id>>; // a ring, or node 8's component

// orderChildren: each group is a child listing its members in `outgoing` order, and the children are ordered by their
// claim, the earliest of `partitions` that a member is, those with none last, then by the place of their first member.
[[nodiscard]] std::vector<step_input> order_child_steps(std::span<child_group const> groups,
                                                        std::span<edge_id const> outgoing,
                                                        partition_birth_ids const& partitions);
// childrenOfOneRing
[[nodiscard]] std::vector<step_input> find_children_of_one_ring(solver_state const& state, layer_births const& births);
}
