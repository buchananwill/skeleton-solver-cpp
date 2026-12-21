#include "fp_guard.h"

#include "collision.h"

#include "arrival.h"
#include "arrivals.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "number_semantics.h"
#include "ray.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/strong_value.h"
#include "solver_state.h"
#include "split_events.h"
#include "stable_sort.h"
#include "step_failure.h"
#include "tolerance_constants.h"
#include "tolerances.h"
#include "vector_math.h"
#include "wall_queries.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
using split_attempt_outcome = step_result<std::optional<collision_event>>;
using instigator_arrival = strong_value<struct instigator_arrival_tag, arrival>;
using target_arrival = strong_value<struct target_arrival_tag, arrival>;

struct pair_meeting
{
    colliding_edges pair;
    ray_intersection meeting;
};

struct pair_arrivals
{
    instigator_arrival instigator;
    target_arrival target;
};

[[nodiscard]] bool is_either_accepted(solver_state const& state, colliding_edges pair);
[[nodiscard]] collision_type classify_adjacency(solver_state const& state, colliding_edges pair);
[[nodiscard]] std::optional<ray_intersection> find_meeting(solver_state const& state, colliding_edges pair,
                                                           ray_intersection met);
[[nodiscard]] vector_length get_head_on_separation(ray_intersection met);
[[nodiscard]] std::optional<ray_intersection> meet_head_on(solver_state const& state, colliding_edges pair,
                                                           vector_length separation); // meetHeadOn
[[nodiscard]] pair_arrivals read_pair_arrivals(graph const& solved, pair_meeting where);
[[nodiscard]] collision_type classify_pair(solver_state const& state, colliding_edges pair, pair_arrivals read);
[[nodiscard]] collision_event make_pair_event(solver_state const& state, pair_meeting where, pair_arrivals read,
                                              collision_type type);
[[nodiscard]] priced_events collect_splits(std::span<split_attempt_outcome const> outcomes);
[[nodiscard]] priced_events price_splits(solver_state const& state, colliding_edges pair);
[[nodiscard]] priced_events price_against_wall(solver_state const& state, colliding_edges pair);
[[nodiscard]] priced_events price_pair(solver_state const& state, colliding_edges pair); // collideEdges
void mark_out_of_bounds(solver_state const& state, instigator_id instigator, std::vector<collision_event>& events);
[[nodiscard]] bool is_priced_event(collision_event event);
[[nodiscard]] bool precedes_by_arrival(collision_event first, collision_event second);
[[nodiscard]] std::optional<collision_event> find_first_by_arrival(std::vector<collision_event> candidates);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(collision_avoids_fusion)

priced_events collide_interior_edges(solver_state const& state, colliding_edges pair)
{
    ray_intersection const met =
        intersect_rays(make_edge_ray(state.graph, pair.instigator.value), make_edge_ray(state.graph, pair.target.value),
                       state.tolerances.lane, state.tolerances.resolution);
    std::optional<ray_intersection> const meeting = find_meeting(state, pair, met);
    if (!meeting.has_value())
    {
        return std::vector<collision_event>{};
    }
    pair_meeting const where{.pair = pair, .meeting = *meeting};
    pair_arrivals const read = read_pair_arrivals(state.graph, where);
    priced_events splits = price_splits(state, pair);
    if (std::holds_alternative<step_failure_kind>(splits))
    {
        return splits;
    }
    std::vector<collision_event> events = std::move(std::get<std::vector<collision_event>>(splits));
    events.push_back(make_pair_event(state, where, read, classify_pair(state, pair, read)));
    return events;
}

priced_events find_or_compute_collision(solver_state& state, colliding_edges pair)
{
    if (is_either_accepted(state, pair))
    {
        return std::vector<collision_event>{};
    }
    if (is_reflex(state, pair.instigator.value))
    {
        return price_pair(state, pair);
    }
    std::array<int, 2> const key{pair.instigator.value.value, pair.target.value.value};
    if (state.memo.events.contains(key))
    {
        return state.memo.events.at(key);
    }
    priced_events priced = price_pair(state, pair);
    if (std::holds_alternative<std::vector<collision_event>>(priced))
    {
        state.memo.events.insert_or_assign(key, std::get<std::vector<collision_event>>(priced));
    }
    return priced;
}

collision_event price_head_on_pair(solver_state const& state, colliding_edges pair)
{
    graph const& solved = state.graph;
    vector_length const separation = normalise_vector(subtract(get_source_position(solved, pair.target.value),
                                                               get_source_position(solved, pair.instigator.value)))
                                         .length;
    // Where the weighted rates cancel there is no time at which the two agree, so they meet at the midpoint.
    std::optional<ray_intersection> const met = meet_head_on(state, pair, separation);
    ray_intersection const meeting = met.value_or(ray_intersection{.first = first_ray_distance{separation.value / 2},
                                                                   .second = second_ray_distance{separation.value / 2},
                                                                   .kind = intersection_kind::head_on});
    pair_meeting const where{.pair = pair, .meeting = meeting};
    return make_pair_event(state, where, read_pair_arrivals(solved, where), classify_adjacency(state, pair));
}

std::optional<collision_event> find_best_collision(std::span<collision_event const> events)
{
    std::vector<collision_event> priced;
    std::ranges::copy_if(events, std::back_inserter(priced), is_priced_event);
    std::optional<collision_event> const best = find_first_by_arrival(std::move(priced));
    if (best.has_value())
    {
        return best;
    }
    return find_first_by_arrival(std::vector<collision_event>(events.begin(), events.end()));
}

bool is_either_accepted(solver_state const& state, colliding_edges pair)
{
    return is_accepted(state, pair.instigator.value) || is_accepted(state, pair.target.value);
}

collision_type classify_adjacency(solver_state const& state, colliding_edges pair)
{
    return are_neighbours(state, pair) ? collision_type::interior_pair : collision_type::interior_non_adjacent;
}

std::optional<ray_intersection> find_meeting(solver_state const& state, colliding_edges pair, ray_intersection met)
{
    switch (met.kind)
    {
    case intersection_kind::converging:
    case intersection_kind::co_linear_from_1:
        return met;
    case intersection_kind::head_on:
        return meet_head_on(state, pair, get_head_on_separation(met));
    case intersection_kind::parallel:
    case intersection_kind::diverging:
    case intersection_kind::identical_source:
    case intersection_kind::co_linear_from_2:
        return std::nullopt;
    }
    return std::nullopt;
}

// intersect_opposed_rays gives both distances as the separation of the two sources.
vector_length get_head_on_separation(ray_intersection met)
{
    return vector_length{met.first.value};
}

std::optional<ray_intersection> meet_head_on(solver_state const& state, colliding_edges pair, vector_length separation)
{
    graph const& solved = state.graph;
    edge_id const first = pair.instigator.value;
    edge_id const second = pair.target.value;
    exterior_id const first_parent = get_clockwise_parent(solved, first);
    exterior_id const second_parent = get_clockwise_parent(solved, second);
    double const first_rate = compute_rate_against_wall(solved, first, first_parent);
    double const second_rate = compute_rate_against_wall(solved, second, second_parent);
    double const first_weight = get_weight(solved, first_parent);
    double const second_weight = get_weight(solved, second_parent);
    double const first_term = first_rate * second_weight;
    double const second_term = second_rate * first_weight;
    double const combined_rate = first_term + second_term;
    double const cancellation_bound =
        compute_weighted_rate_sum_rounding_bound(weighted_rate_term{first_term}, weighted_rate_term{second_term},
                                                 edge_weight{first_weight}, edge_weight{second_weight});
    if (std::fabs(combined_rate) <= cancellation_bound)
    {
        return std::nullopt;
    }
    double const first_offset = get_source_offset(solved, first);
    double const second_offset = get_source_offset(solved, second);
    double const first_along =
        (second_offset * first_weight - first_offset * second_weight + separation.value * second_rate * first_weight)
        / combined_rate;
    double const second_along = separation.value - first_along;
    return ray_intersection{.first = first_ray_distance{first_along},
                            .second = second_ray_distance{second_along},
                            .kind = intersection_kind::head_on};
}

pair_arrivals read_pair_arrivals(graph const& solved, pair_meeting where)
{
    return pair_arrivals{.instigator = instigator_arrival{make_arrival(solved, where.pair.instigator.value,
                                                                       ray_distance{where.meeting.first.value})},
                         .target = target_arrival{
                             make_arrival(solved, where.pair.target.value, ray_distance{where.meeting.second.value})}};
}

collision_type classify_pair(solver_state const& state, colliding_edges pair, pair_arrivals read)
{
    bool const is_divergent =
        compare_arrivals(read.instigator.value, read.target.value, simultaneity_window_length{held_simultaneity_window})
        != arrival_order::same;
    bool const has_no_offset = read.instigator.value.distance.value <= 0;
    if (is_divergent || has_no_offset)
    {
        return collision_type::phantom_divergent_offset;
    }
    return classify_adjacency(state, pair);
}

collision_event make_pair_event(solver_state const& state, pair_meeting where, pair_arrivals read, collision_type type)
{
    ray const instigator_ray = make_edge_ray(state.graph, where.pair.instigator.value);
    return collision_event{.arrival = get_later_arrival(read.instigator.value, read.target.value),
                           .position = position_along_ray(instigator_ray, ray_distance{where.meeting.first.value}),
                           .edges = where.pair,
                           .intersection = where.meeting.kind,
                           .type = type,
                           .struck_segment = std::nullopt};
}

priced_events collect_splits(std::span<split_attempt_outcome const> outcomes)
{
    std::vector<collision_event> splits;
    for (split_attempt_outcome const& outcome : outcomes)
    {
        if (std::holds_alternative<step_failure_kind>(outcome))
        {
            return std::get<step_failure_kind>(outcome);
        }
        auto const& split = std::get<std::optional<collision_event>>(outcome);
        if (split.has_value())
        {
            splits.push_back(*split);
        }
    }
    return splits;
}

priced_events price_splits(solver_state const& state, colliding_edges pair)
{
    bool const can_split = is_reflex(state, pair.instigator.value)
                           && get_edge_rank(state.graph, pair.instigator.value) == edge_rank::primary;
    if (!can_split)
    {
        return std::vector<collision_event>{};
    }
    return collect_splits(
        std::array<split_attempt_outcome, 2>{make_split_via_bisector(state, pair, ring_direction::widdershins),
                                             make_split_via_bisector(state, pair, ring_direction::clockwise)});
}

priced_events price_against_wall(solver_state const& state, colliding_edges pair)
{
    if (!is_reflex(state, pair.instigator.value))
    {
        return std::vector<collision_event>{};
    }
    return collect_splits(std::array<split_attempt_outcome, 1>{
        make_split_from_wall(state, pair.instigator, to_exterior_id(pair.target.value))});
}

priced_events price_pair(solver_state const& state, colliding_edges pair)
{
    if (is_either_accepted(state, pair))
    {
        return std::vector<collision_event>{};
    }
    bool const is_wall_target = get_edge_rank(state.graph, pair.target.value) == edge_rank::exterior;
    priced_events priced = is_wall_target ? price_against_wall(state, pair) : collide_interior_edges(state, pair);
    if (std::holds_alternative<step_failure_kind>(priced))
    {
        return priced;
    }
    auto& events = std::get<std::vector<collision_event>>(priced);
    mark_out_of_bounds(state, pair.instigator, events);
    return priced;
}

void mark_out_of_bounds(solver_state const& state, instigator_id instigator, std::vector<collision_event>& events)
{
    graph const& solved = state.graph;
    std::optional<offset_time> const bound = get_interior_edge(solved, instigator.value).max_offset;
    bool const is_unbounded = !bound.has_value() || !is_truthy(bound->value);
    if (is_unbounded)
    {
        return;
    }
    double const bound_weight = get_weight(solved, get_clockwise_parent(solved, instigator.value));
    arrival const limit{.distance = arrival_distance{bound->value * bound_weight}, .weight = edge_weight{bound_weight}};
    for (collision_event& event : events)
    {
        if (compare_arrivals(event.arrival, limit, simultaneity_window_length{0.0}) == arrival_order::later)
        {
            event.type = collision_type::out_of_bounds;
        }
    }
}

bool is_priced_event(collision_event event)
{
    return event.type != collision_type::phantom_divergent_offset && event.type != collision_type::out_of_bounds;
}

bool precedes_by_arrival(collision_event first, collision_event second)
{
    return compare_by_arrival(first.arrival, second.arrival) == arrival_order::earlier;
}

// The front of a full stable sort, as upstream's: a NaN arrival makes the order inconsistent, so it is no minimum.
std::optional<collision_event> find_first_by_arrival(std::vector<collision_event> candidates)
{
    sort_stably(std::span<collision_event>{candidates}, precedes_by_arrival);
    if (candidates.empty())
    {
        return std::nullopt;
    }
    return candidates.front();
}
}

#include "fp_guard_end.h"
