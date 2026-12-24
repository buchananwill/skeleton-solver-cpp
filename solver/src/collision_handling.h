#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/vector2.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <vector>

// collision-handling.ts
namespace skeleton_solver::detail
{
struct collision_event;
struct layer_links;
struct solver_state;

// handleCollisionEvent: resolves one event and gives the births it links as pending in `layer`: one for a collapse, two
// for a vertex meeting or a split, none where either participant is accepted. The pair's adjacency is asked of the
// links as stored now, never of the event's type.
// Preconditions: the instigator is an interior bisector, and a split-typed event (`interior_against_exterior`) carries
// its struck segment, as every event the pricing makes does; a split without one has no failure kind and is not
// guarded. A target that is no bisector must be the wall of a split-typed event.
[[nodiscard]] step_result<std::vector<birth_token>> handle_collision_event(solver_state& state, layer_links& layer,
                                                                           collision_event event);
// terminateEdgesAtPoint of one edge: ends it at the node found or added at `position`, and gives that node.
[[nodiscard]] step_result<node_id> end_edge_at_position(solver_state& state, edge_id ending, vector2 position);
}
