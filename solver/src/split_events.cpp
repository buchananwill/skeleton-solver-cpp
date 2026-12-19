#include "fp_guard.h"

#include "split_events.h"

#include "arrival.h"
#include "arrivals.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "ray.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "split_validation.h"
#include "step_failure.h"
#include "tolerances.h"
#include "vector_math.h"
#include "wall_time.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <cmath>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
using parent_rate = strong_value<struct parent_rate_tag, double>;
using split_rate = strong_value<struct split_rate_tag, double>;
using rate_divisor = strong_value<struct rate_divisor_tag, double>;
using split_outcome = step_result<std::optional<collision_event>>;

// SplitPricing, less its budgets.
struct split_pricing
{
    clockwise_weight clockwise;
    edge_weight wall;
    parent_rate against_parent;
    split_rate towards_wall;
    rate_divisor divisor;
};

// SplitOffsetResult, less its budgets: the arrival, the event point and the instigator against the wall's ray.
struct split_offset
{
    arrival at;
    vector2 position;
    intersection_kind kind{};
};

[[nodiscard]] bisector_basis bisector_basis_of(graph const& solved, edge_id bisector);
[[nodiscard]] wall_basis wall_basis_of(graph const& solved, exterior_id wall);
[[nodiscard]] split_outcome make_no_split();
[[nodiscard]] bool is_settled(split_outcome const& outcome);
[[nodiscard]] bool is_behind_wall(graph const& solved, edge_id instigator, exterior_id wall);
[[nodiscard]] bool is_wall_or_parent_accepted(solver_state const& state, edge_id instigator, exterior_id wall);
[[nodiscard]] bool reaches_supporting_line(ray_intersection met, coaxiality_floor_length lane);
[[nodiscard]] std::optional<split_pricing> find_split_pricing(graph const& solved, edge_id instigator, exterior_id wall,
                                                              split_rate towards_wall);
[[nodiscard]] std::optional<split_offset> find_offset_via_incenter(solver_state const& state, edge_id instigator,
                                                                   exterior_id wall);
[[nodiscard]] std::optional<split_offset> find_offset_by_direct_strike(solver_state const& state, edge_id instigator,
                                                                       exterior_id wall, ray_intersection forward);
[[nodiscard]] std::optional<wavefront_segment> find_first_unrefused(solver_state const& state, instigator_id instigator,
                                                                    std::span<wavefront_segment const> validating);
[[nodiscard]] collision_event make_split_event(split_offset const& offset, instigator_id instigator, exterior_id wall,
                                               wavefront_segment struck);
[[nodiscard]] split_outcome make_incenter_split(solver_state const& state, instigator_id instigator, exterior_id wall);
[[nodiscard]] split_outcome make_unblocked_incenter_split(solver_state const& state, instigator_id instigator,
                                                          exterior_id wall);
[[nodiscard]] split_outcome make_direct_split(solver_state const& state, instigator_id instigator, exterior_id wall,
                                              ray_intersection forward);
[[nodiscard]] split_outcome make_split_after_direct_strike(solver_state const& state, instigator_id instigator,
                                                           exterior_id wall);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(split_events_avoids_fusion)

double compute_incenter_rate(bisector_basis instigator, wall_basis wall)
{
    return -cross(instigator.value, wall.value);
}

double compute_strike_rate(bisector_basis instigator, wall_basis wall)
{
    return cross(negate(instigator.value), wall.value);
}

split_outcome make_split_via_bisector(solver_state const& state, colliding_edges pair, ring_direction direction)
{
    graph const& solved = state.graph;
    edge_id const target = pair.target.value;
    bool const has_no_split = get_edge_rank(solved, pair.instigator.value) != edge_rank::primary
                              || get_edge_rank(solved, target) == edge_rank::exterior;
    if (has_no_split)
    {
        return make_no_split();
    }
    exterior_id const wall = direction == ring_direction::clockwise ? get_widdershins_parent(solved, target)
                                                                    : get_clockwise_parent(solved, target);
    return make_unblocked_incenter_split(state, pair.instigator, wall);
}

split_outcome make_split_from_wall(solver_state const& state, instigator_id instigator, exterior_id wall)
{
    graph const& solved = state.graph;
    ray const instigator_ray = make_edge_ray(solved, instigator.value);
    ray const wall_ray = make_edge_ray(solved, to_edge_id(wall));
    ray const reversed_wall_ray{.source = wall_ray.source, .basis = ray_basis{negate(wall_ray.basis.value)}};
    coaxiality_floor_length const lane = state.tolerances.lane;
    sine_bar const resolution = state.tolerances.resolution;
    ray_intersection const forward = intersect_rays(instigator_ray, wall_ray, lane, resolution);
    ray_intersection const reversed = intersect_rays(instigator_ray, reversed_wall_ray, lane, resolution);
    if (!reaches_supporting_line(forward, lane) && !reaches_supporting_line(reversed, lane))
    {
        return make_no_split();
    }
    if (is_behind_wall(solved, instigator.value, wall))
    {
        return make_no_split();
    }
    split_outcome const direct = make_direct_split(state, instigator, wall, forward);
    if (is_settled(direct))
    {
        return direct;
    }
    return make_split_after_direct_strike(state, instigator, wall);
}

bisector_basis bisector_basis_of(graph const& solved, edge_id bisector)
{
    return bisector_basis{get_edge(solved, bisector).basis};
}

wall_basis wall_basis_of(graph const& solved, exterior_id wall)
{
    return wall_basis{get_edge(solved, to_edge_id(wall)).basis};
}

split_outcome make_no_split()
{
    return std::optional<collision_event>{};
}

bool is_settled(split_outcome const& outcome)
{
    if (std::holds_alternative<step_failure_kind>(outcome))
    {
        return true;
    }
    return std::get<std::optional<collision_event>>(outcome).has_value();
}

bool is_behind_wall(graph const& solved, edge_id instigator, exterior_id wall)
{
    return cross(get_edge(solved, instigator).basis, wall_basis_of(solved, wall).value) > 0;
}

bool is_wall_or_parent_accepted(solver_state const& state, edge_id instigator, exterior_id wall)
{
    return is_accepted(state, to_edge_id(wall))
           || is_accepted(state, to_edge_id(get_clockwise_parent(state.graph, instigator)))
           || is_accepted(state, to_edge_id(get_widdershins_parent(state.graph, instigator)));
}

bool reaches_supporting_line(ray_intersection met, coaxiality_floor_length lane)
{
    return met.kind == intersection_kind::converging
           || (met.first.value > 0 && std::fabs(met.second.value) < lane.value);
}

std::optional<split_pricing> find_split_pricing(graph const& solved, edge_id instigator, exterior_id wall,
                                                split_rate towards_wall)
{
    exterior_id const parent = get_clockwise_parent(solved, instigator);
    double const clockwise_speed = get_weight(solved, parent);
    double const wall_speed = get_weight(solved, wall);
    double const against_parent = cross(get_edge(solved, instigator).basis, get_edge(solved, to_edge_id(parent)).basis);
    double const term_against_parent = against_parent * wall_speed;
    double const term_towards_wall = towards_wall.value * clockwise_speed;
    double const divisor = term_against_parent + term_towards_wall;
    double const bound = compute_weighted_rate_sum_rounding_bound(
        weighted_rate_term{term_against_parent}, weighted_rate_term{term_towards_wall}, edge_weight{clockwise_speed},
        edge_weight{wall_speed});
    if (std::fabs(divisor) <= bound)
    {
        return std::nullopt;
    }
    return split_pricing{.clockwise = clockwise_weight{clockwise_speed},
                         .wall = edge_weight{wall_speed},
                         .against_parent = parent_rate{against_parent},
                         .towards_wall = towards_wall,
                         .divisor = rate_divisor{divisor}};
}

std::optional<split_offset> find_offset_via_incenter(solver_state const& state, edge_id instigator, exterior_id wall)
{
    graph const& solved = state.graph;
    ray const instigator_ray = make_edge_ray(solved, instigator);
    std::optional<split_pricing> const pricing = find_split_pricing(
        solved, instigator, wall,
        split_rate{compute_incenter_rate(bisector_basis_of(solved, instigator), wall_basis_of(solved, wall))});
    if (!pricing.has_value())
    {
        return std::nullopt;
    }
    double const source_from_parent = get_source_offset(solved, instigator);
    double const source_from_wall = inward_distance_from_wall(solved, wall, instigator_ray.source.value);
    double const along = (source_from_wall * pricing->clockwise.value - source_from_parent * pricing->wall.value)
                         / pricing->divisor.value;
    double const travelled_offset = along * pricing->against_parent.value;
    double const distance = source_from_parent + travelled_offset;
    if (distance < 0)
    {
        return std::nullopt;
    }
    ray_intersection const met = intersect_rays(instigator_ray, make_edge_ray(solved, to_edge_id(wall)),
                                                state.tolerances.lane, state.tolerances.resolution);
    return split_offset{
        .at = arrival{.distance = arrival_distance{distance}, .weight = edge_weight{pricing->clockwise.value}},
        .position = position_along_ray(instigator_ray, ray_distance{along}),
        .kind = met.kind};
}

std::optional<split_offset> find_offset_by_direct_strike(solver_state const& state, edge_id instigator,
                                                         exterior_id wall, ray_intersection forward)
{
    graph const& solved = state.graph;
    std::optional<split_pricing> const pricing = find_split_pricing(
        solved, instigator, wall,
        split_rate{compute_strike_rate(bisector_basis_of(solved, instigator), wall_basis_of(solved, wall))});
    if (!pricing.has_value())
    {
        return std::nullopt;
    }
    double const along =
        forward.first.value * pricing->towards_wall.value * pricing->clockwise.value / pricing->divisor.value;
    double const distance = along * pricing->against_parent.value;
    return split_offset{
        .at = arrival{.distance = arrival_distance{distance}, .weight = edge_weight{pricing->clockwise.value}},
        .position = position_along_ray(make_edge_ray(solved, instigator), ray_distance{along}),
        .kind = forward.kind};
}

std::optional<wavefront_segment> find_first_unrefused(solver_state const& state, instigator_id instigator,
                                                      std::span<wavefront_segment const> validating)
{
    for (wavefront_segment const& segment : validating)
    {
        if (!is_refused_by_neighbours(state, instigator, segment))
        {
            return segment;
        }
    }
    return std::nullopt;
}

collision_event make_split_event(split_offset const& offset, instigator_id instigator, exterior_id wall,
                                 wavefront_segment struck)
{
    return collision_event{
        .arrival = offset.at,
        .position = offset.position,
        .edges = colliding_edges{.instigator = instigator, .target = collision_target_id{to_edge_id(wall)}},
        .intersection = offset.kind,
        .type = collision_type::interior_against_exterior,
        .struck_segment = struck};
}

split_outcome make_incenter_split(solver_state const& state, instigator_id instigator, exterior_id wall)
{
    std::optional<split_offset> const offset = find_offset_via_incenter(state, instigator.value, wall);
    if (!offset.has_value())
    {
        return make_no_split();
    }
    step_result<std::vector<wavefront_segment>> const validating =
        find_validating_segments(state, instigator, wall, offset->at);
    if (std::holds_alternative<step_failure_kind>(validating))
    {
        return std::get<step_failure_kind>(validating);
    }
    std::optional<wavefront_segment> const struck =
        find_first_unrefused(state, instigator, std::get<std::vector<wavefront_segment>>(validating));
    if (!struck.has_value())
    {
        return make_no_split();
    }
    return std::optional<collision_event>{make_split_event(*offset, instigator, wall, *struck)};
}

split_outcome make_unblocked_incenter_split(solver_state const& state, instigator_id instigator, exterior_id wall)
{
    bool const is_blocked = is_wall_or_parent_accepted(state, instigator.value, wall)
                            || is_behind_wall(state.graph, instigator.value, wall);
    if (is_blocked)
    {
        return make_no_split();
    }
    return make_incenter_split(state, instigator, wall);
}

split_outcome make_direct_split(solver_state const& state, instigator_id instigator, exterior_id wall,
                                ray_intersection forward)
{
    std::optional<split_offset> const offset = find_offset_by_direct_strike(state, instigator.value, wall, forward);
    if (!offset.has_value())
    {
        return make_no_split();
    }
    step_result<std::vector<wavefront_segment>> const validating =
        find_validating_segments(state, instigator, wall, offset->at);
    if (std::holds_alternative<step_failure_kind>(validating))
    {
        return std::get<step_failure_kind>(validating);
    }
    auto const& segments = std::get<std::vector<wavefront_segment>>(validating);
    if (segments.empty())
    {
        return make_no_split();
    }
    return std::optional<collision_event>{make_split_event(*offset, instigator, wall, segments.front())};
}

split_outcome make_split_after_direct_strike(solver_state const& state, instigator_id instigator, exterior_id wall)
{
    if (get_edge_rank(state.graph, instigator.value) == edge_rank::secondary)
    {
        return make_no_split();
    }
    if (is_wall_or_parent_accepted(state, instigator.value, wall))
    {
        return step_failure_kind::accepted_parent;
    }
    return make_incenter_split(state, instigator, wall);
}
}

#include "fp_guard_end.h"
