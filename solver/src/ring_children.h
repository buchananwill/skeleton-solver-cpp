#pragma once

#include "ring_components.h"
#include "step_failure.h"

#include <span>
#include <vector>

// algorithm-complex-cases.ts: childrenOfSeveralRings and componentsAsChildren.
namespace skeleton_solver::detail
{
struct collision_event;
struct layer_births;
struct solver_state;
struct step_input;

// The time of the earliest arrival, the first kept on a tie; `events` must not be empty.
[[nodiscard]] layer_time find_layer_time(std::span<collision_event const> events);
// childrenOfSeveralRings: flat rings close in the step and every other ring goes to its component, one child each; with
// no events it fails as no_final_event and closes nothing, where upstream's reduce throws on the empty set (SSC.D569).
[[nodiscard]] step_result<std::vector<step_input>> close_rings_into_children(solver_state& state,
                                                                             step_input const& input,
                                                                             std::span<collision_event const> events,
                                                                             layer_births const& births);
}
