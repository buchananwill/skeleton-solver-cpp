#include "fp_guard.h"

#include "layer_events.h"

#include "arrival.h"
#include "arrivals.h"
#include "collision.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "step_failure.h"
#include "tolerance_constants.h"
#include "wavefront_member.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] std::vector<edge_id> find_exterior_parents(graph const& solved, std::span<edge_id const> members);
[[nodiscard]] priced_events price_against_targets(solver_state& state, instigator_id instigator,
                                                  std::span<edge_id const> targets);

step_result<std::vector<collision_event>> create_collisions(solver_state& state, std::span<edge_id const> members)
{
    std::vector<edge_id> const exterior_parents = find_exterior_parents(state.graph, members);
    std::vector<collision_event> gathered;
    for (edge_id const member : members)
    {
        std::vector<edge_id> targets{members.begin(), members.end()};
        if (is_primary_reflex(state, member))
        {
            targets.insert(targets.end(), exterior_parents.begin(), exterior_parents.end());
        }
        priced_events const priced = price_against_targets(state, instigator_id{member}, targets);
        if (std::holds_alternative<step_failure_kind>(priced))
        {
            return std::get<step_failure_kind>(priced);
        }
        std::ranges::copy_if(std::get<std::vector<collision_event>>(priced), std::back_inserter(gathered),
                             is_priced_event);
    }
    return gathered;
}

std::vector<collision_event> select_layer_window(std::span<collision_event const> events)
{
    std::vector<collision_event> sorted{events.begin(), events.end()};
    sort_stably(std::span<collision_event>{sorted}, precedes_by_arrival);
    std::vector<collision_event> window;
    std::optional<arrival> best;
    for (collision_event const& event : sorted)
    {
        // Decision 44: the best is replaced only by an exactly earlier event, which the sorted order gives only where
        // the sort's comparison is inconsistent.
        if (!best.has_value() || compare_by_arrival(event.arrival, *best) == arrival_order::earlier)
        {
            best = event.arrival;
        }
        arrival_order const against_best =
            compare_arrivals(event.arrival, *best, simultaneity_window_length{held_simultaneity_window});
        if (against_best == arrival_order::later)
        {
            break;
        }
        window.push_back(event);
    }
    return window;
}

std::vector<edge_id> find_exterior_parents(graph const& solved, std::span<edge_id const> members)
{
    std::vector<edge_id> parents;
    std::ranges::transform(members, std::back_inserter(parents), [&solved](edge_id member) {
        return get_interior_edge(solved, member).clockwise_parent.value;
    });
    if (!members.empty())
    {
        parents.push_back(get_interior_edge(solved, members.front()).widdershins_parent.value);
    }
    return parents;
}

priced_events price_against_targets(solver_state& state, instigator_id instigator, std::span<edge_id const> targets)
{
    std::vector<collision_event> priced;
    for (edge_id const target : targets)
    {
        priced_events const found = find_or_compute_collision(
            state, colliding_edges{.instigator = instigator, .target = collision_target_id{target}});
        if (std::holds_alternative<step_failure_kind>(found))
        {
            return found;
        }
        auto const& events = std::get<std::vector<collision_event>>(found);
        priced.insert(priced.end(), events.begin(), events.end());
    }
    return priced;
}
}

#include "fp_guard_end.h"
