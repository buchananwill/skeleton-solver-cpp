#pragma once

#include "step_failure.h"
#include "wavefront_member.h"

#include <vector>

// collision-handling.ts
namespace skeleton_solver::detail
{
struct collision_event;
struct layer_links;
struct solver_state;

// handleCollisionEvent: resolves one event and gives the births it links as pending in `layer`, none where either
// participant is accepted. A split event with no struck segment fails, as `broken_wavefront_link`, before anything
// changes. The pair's adjacency is asked of the links as stored now, never of the event's type.
[[nodiscard]] step_result<std::vector<birth_token>> handle_collision_event(solver_state& state, layer_links& layer,
                                                                           collision_event event);
}
