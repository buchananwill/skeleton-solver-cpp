#pragma once

#include "skeleton_solver/element_ids.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <optional>

// generate-split-event.ts, less its budgets.
namespace skeleton_solver::detail
{
struct collision_event;
struct colliding_edges;
struct solver_state;
enum class ring_direction;

// generateSplitEventViaBisector: the incenter form against the parent of `pair.target` on the side opposite
// `direction`.
[[nodiscard]] step_result<std::optional<collision_event>>
make_split_via_bisector(solver_state const& state, colliding_edges pair, ring_direction direction);
// generateSplitEventFromTheEdgeItself: the direct strike, then the incenter form.
[[nodiscard]] step_result<std::optional<collision_event>>
make_split_from_wall(solver_state const& state, instigator_id instigator, exterior_id wall);
}
