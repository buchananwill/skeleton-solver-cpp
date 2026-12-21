#pragma once

#include "step_failure.h"

#include <optional>
#include <span>
#include <vector>

// collision-helpers.ts, the pricing of a pair of edges and its memo.
namespace skeleton_solver::detail
{
struct collision_event;
struct colliding_edges;
struct solver_state;

// collideInteriorEdges: the splits of a primary reflex instigator, widdershins first, then the pair's own event.
[[nodiscard]] step_result<std::vector<collision_event>> collide_interior_edges(solver_state const& state,
                                                                               colliding_edges pair);
// findOrComputeCollision with collideEdges; the memo is `state.memo`. The instigator is a bisector.
[[nodiscard]] step_result<std::vector<collision_event>> find_or_compute_collision(solver_state& state,
                                                                                  colliding_edges pair);
[[nodiscard]] collision_event price_head_on_pair(solver_state const& state, colliding_edges pair); // priceHeadOnPair
// bestNonPhantomCollision
[[nodiscard]] std::optional<collision_event> find_best_collision(std::span<collision_event const> events);
}
