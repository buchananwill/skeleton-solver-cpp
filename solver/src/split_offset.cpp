#include "fp_guard.h"

#include "split_offset.h"

#include "arrival.h"
#include "arrivals.h"
#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "ray.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/strong_value.h"
#include "solver_state.h"
#include "tolerances.h"
#include "vector_math.h"
#include "wall_queries.h"
#include "wall_time.h"
#include "wavefront_member.h"

#include <cmath>
#include <optional>

namespace skeleton_solver::detail
{
using parent_rate = strong_value<struct parent_rate_tag, double>;
using split_rate = strong_value<struct split_rate_tag, double>;
using rate_divisor = strong_value<struct rate_divisor_tag, double>;

// SplitPricing, less its budgets.
struct split_pricing
{
    clockwise_weight clockwise;
    edge_weight wall;
    parent_rate against_parent;
    split_rate towards_wall;
    rate_divisor divisor;
};

[[nodiscard]] bisector_basis get_bisector_basis(graph const& solved, edge_id bisector);
// The rate towards the struck wall as the incenter form spells it, -cross(d, e), and as the direct strike spells
// it, cross(-d, e): they differ in the sign of an exact zero.
[[nodiscard]] double compute_incenter_rate(bisector_basis instigator, wall_basis wall);
[[nodiscard]] double compute_strike_rate(bisector_basis instigator, wall_basis wall);
[[nodiscard]] std::optional<split_pricing> find_split_pricing(graph const& solved, edge_id instigator, exterior_id wall,
                                                              split_rate towards_wall);
[[nodiscard]] split_offset make_split_offset(ray instigator, ray_distance travel, arrival at, intersection_kind kind);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(split_offset_avoids_fusion)

double compute_incenter_rate(bisector_basis instigator, wall_basis wall)
{
    return -cross(instigator.value, wall.value);
}

double compute_strike_rate(bisector_basis instigator, wall_basis wall)
{
    return cross(negate(instigator.value), wall.value);
}

bisector_basis get_bisector_basis(graph const& solved, edge_id bisector)
{
    return bisector_basis{get_edge(solved, bisector).basis};
}

std::optional<split_pricing> find_split_pricing(graph const& solved, edge_id instigator, exterior_id wall,
                                                split_rate towards_wall)
{
    exterior_id const parent = get_clockwise_parent(solved, instigator);
    double const clockwise_speed = get_weight(solved, parent);
    double const wall_speed = get_weight(solved, wall);
    double const against_parent = compute_rate_against_wall(solved, instigator, parent);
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

std::optional<split_offset> find_offset_via_incenter(solver_state const& state, instigator_id instigator,
                                                     exterior_id wall)
{
    graph const& solved = state.graph;
    edge_id const bisector = instigator.value;
    ray const instigator_ray = make_edge_ray(solved, bisector);
    std::optional<split_pricing> const pricing = find_split_pricing(
        solved, bisector, wall,
        split_rate{compute_incenter_rate(get_bisector_basis(solved, bisector), get_wall_basis(solved, wall))});
    if (!pricing.has_value())
    {
        return std::nullopt;
    }
    double const source_from_parent = get_source_offset(solved, bisector);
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
    return make_split_offset(
        instigator_ray, ray_distance{along},
        arrival{.distance = arrival_distance{distance}, .weight = edge_weight{pricing->clockwise.value}}, met.kind);
}

std::optional<split_offset> find_offset_by_direct_strike(solver_state const& state, instigator_id instigator,
                                                         exterior_id wall, ray_intersection forward)
{
    graph const& solved = state.graph;
    edge_id const bisector = instigator.value;
    std::optional<split_pricing> const pricing = find_split_pricing(
        solved, bisector, wall,
        split_rate{compute_strike_rate(get_bisector_basis(solved, bisector), get_wall_basis(solved, wall))});
    if (!pricing.has_value())
    {
        return std::nullopt;
    }
    double const along =
        forward.first.value * pricing->towards_wall.value * pricing->clockwise.value / pricing->divisor.value;
    double const distance = along * pricing->against_parent.value;
    return make_split_offset(
        make_edge_ray(solved, bisector), ray_distance{along},
        arrival{.distance = arrival_distance{distance}, .weight = edge_weight{pricing->clockwise.value}}, forward.kind);
}

split_offset make_split_offset(ray instigator, ray_distance travel, arrival at, intersection_kind kind)
{
    return split_offset{.at = at, .position = position_along_ray(instigator, travel), .kind = kind};
}
}

#include "fp_guard_end.h"
