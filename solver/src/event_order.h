#pragma once

#include <span>
#include <vector>

// event-order.ts.
namespace skeleton_solver::detail
{
struct collision_event;
struct colliding_edges;
struct solver_state;

[[nodiscard]] int compare_edge_ids(colliding_edges first, colliding_edges second); // compareEdgeIdLists
// earliestArrivalMoment
[[nodiscard]] std::vector<collision_event> find_earliest_moment(std::span<collision_event const> events);
// inArrivalOrder, as resolvePairwise hands it its tie-break and its precedence
[[nodiscard]] std::vector<collision_event> order_pairwise_events(solver_state const& state,
                                                                 std::span<collision_event const> events);
// compareEdgeIdLists as a sort's precedence
[[nodiscard]] bool precedes_by_edge_ids(collision_event first, collision_event second);
}
