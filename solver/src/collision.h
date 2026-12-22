#pragma once

#include "skeleton_solver/element_ids.h"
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

using priced_events = step_result<std::vector<collision_event>>;

// collideInteriorEdges: the splits of a primary reflex instigator, widdershins first, then the pair's own event.
[[nodiscard]] priced_events collide_interior_edges(solver_state const& state, colliding_edges pair);
// findOrComputeCollision with collideEdges; the memo is `state.memo`. The instigator is a bisector.
[[nodiscard]] priced_events find_or_compute_collision(solver_state& state, colliding_edges pair);
[[nodiscard]] collision_event price_head_on_pair(solver_state const& state, colliding_edges pair); // priceHeadOnPair
// bestNonPhantomCollision
[[nodiscard]] std::optional<collision_event> find_best_collision(std::span<collision_event const> events);
[[nodiscard]] bool is_either_accepted(solver_state const& state, colliding_edges pair);
// An event that is neither phantom nor out of bounds.
[[nodiscard]] bool is_priced_event(collision_event event);
// An event of an instigator against a wall (`interior_against_exterior`).
[[nodiscard]] bool is_split_event(collision_event event);
// The order a stable sort of events by arrival takes: `first` is exactly earlier than `second`.
[[nodiscard]] bool precedes_by_arrival(collision_event first, collision_event second);
// A reflex bisector of primary rank: the instigators that can split.
[[nodiscard]] bool is_primary_reflex(solver_state const& state, edge_id bisector);
}
