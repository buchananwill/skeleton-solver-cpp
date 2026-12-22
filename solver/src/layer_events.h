#pragma once

#include "skeleton_solver/element_ids.h"
#include "step_failure.h"

#include <span>
#include <vector>

// algorithm-complex-cases.ts: the events a layer is gathered from and the layer's window on them.
namespace skeleton_solver::detail
{
struct collision_event;
struct solver_state;

// createCollisions with exteriorParentsOfSubPolygon: instigator by instigator in `members`' order, each priced against
// every member and, where it is a primary reflex one, against every exterior parent of `members`; phantom and
// out-of-bounds events are dropped. The memo of `state` grows.
// Preconditions: every id of `members` is an interior bisector of `state`'s graph, as the step's bisectors are, since
// their parents are read unchecked. `members` is never empty in a step (it has at least three); an empty one gathers
// nothing, where upstream throws, and that guard is what keeps its first member from being read.
[[nodiscard]] step_result<std::vector<collision_event>> create_collisions(solver_state& state,
                                                                          std::span<edge_id const> members);
// layerWindow: the prefix of `events` in arrival order that is within the held window of the earliest arrival.
[[nodiscard]] std::vector<collision_event> select_layer_window(std::span<collision_event const> events);
}
