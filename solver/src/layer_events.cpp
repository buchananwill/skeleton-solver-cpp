#include "fp_guard.h"

#include "layer_events.h"

#include "arrivals.h"
#include "collision.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "geometry_roles.h"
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
[[nodiscard]] bool is_resolvable_event(collision_event event);
[[nodiscard]] std::optional<step_failure_kind> price_against_targets(solver_state& state, instigator_id instigator,
                                                                     std::span<edge_id const> targets,
                                                                     std::vector<collision_event>& priced);
[[nodiscard]] bool checks_exterior_walls(solver_state const& state, edge_id member);

step_result<std::vector<collision_event>> create_collisions(solver_state& state, std::span<edge_id const> members)
{
    std::vector<edge_id> const exterior_parents = find_exterior_parents(state.graph, members);
    std::vector<collision_event> gathered;
    for (edge_id const member : members)
    {
        bool const is_checked_against_walls = checks_exterior_walls(state, member);
        std::vector<collision_event> priced;
        std::optional<step_failure_kind> failure = price_against_targets(state, instigator_id{member}, members, priced);
        if (!failure.has_value() && is_checked_against_walls)
        {
            failure = price_against_targets(state, instigator_id{member}, exterior_parents, priced);
        }
        if (failure.has_value())
        {
            return *failure;
        }
        std::ranges::copy_if(priced, std::back_inserter(gathered), is_resolvable_event);
    }
    return gathered;
}

std::vector<collision_event> select_layer_window(std::span<collision_event const> events)
{
    std::vector<collision_event> sorted{events.begin(), events.end()};
    sort_stably(std::span<collision_event>{sorted}, [](collision_event first, collision_event second) {
        return compare_by_arrival(first.arrival, second.arrival) == arrival_order::earlier;
    });
    std::vector<collision_event> window;
    std::optional<arrival> best;
    for (collision_event const& event : sorted)
    {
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

// Each member's clockwise parent, then the widdershins parent of the first; none for no member.
std::vector<edge_id> find_exterior_parents(graph const& solved, std::span<edge_id const> members)
{
    std::vector<edge_id> parents;
    for (edge_id const member : members)
    {
        parents.push_back(to_edge_id(get_clockwise_parent(solved, member)));
    }
    if (!members.empty())
    {
        parents.push_back(to_edge_id(get_widdershins_parent(solved, members.front())));
    }
    return parents;
}

bool is_resolvable_event(collision_event event)
{
    switch (event.type)
    {
    case collision_type::interior_pair:
    case collision_type::interior_non_adjacent:
    case collision_type::interior_against_exterior:
        return true;
    case collision_type::phantom_divergent_offset:
    case collision_type::out_of_bounds:
        return false;
    }
    return false;
}

std::optional<step_failure_kind> price_against_targets(solver_state& state, instigator_id instigator,
                                                       std::span<edge_id const> targets,
                                                       std::vector<collision_event>& priced)
{
    for (edge_id const target : targets)
    {
        priced_events found = find_or_compute_collision(
            state, colliding_edges{.instigator = instigator, .target = collision_target_id{target}});
        if (std::holds_alternative<step_failure_kind>(found))
        {
            return std::get<step_failure_kind>(found);
        }
        auto const& events = std::get<std::vector<collision_event>>(found);
        priced.insert(priced.end(), events.begin(), events.end());
    }
    return std::nullopt;
}

bool checks_exterior_walls(solver_state const& state, edge_id member)
{
    return is_reflex(state, member) && get_edge_rank(state.graph, member) == edge_rank::primary;
}
}

#include "fp_guard_end.h"
