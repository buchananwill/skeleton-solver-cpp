#pragma once

#include "exterior_graph.h"
#include "geometry_roles.h"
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

// The rate towards the struck wall as the incenter form spells it, -cross(d, e), and as the direct strike spells it,
// cross(-d, e): they differ in the sign of an exact zero.
[[nodiscard]] double compute_incenter_rate(bisector_basis instigator, wall_basis wall);
[[nodiscard]] double compute_strike_rate(bisector_basis instigator, wall_basis wall);
// generateSplitEventViaBisector: the incenter form against the parent of `pair.target` on the side opposite
// `direction`.
[[nodiscard]] step_result<std::optional<collision_event>>
make_split_via_bisector(solver_state const& state, colliding_edges pair, ring_direction direction);
// generateSplitEventFromTheEdgeItself: the direct strike, then the incenter form.
[[nodiscard]] step_result<std::optional<collision_event>>
make_split_from_wall(solver_state const& state, instigator_id instigator, exterior_id wall);
}
