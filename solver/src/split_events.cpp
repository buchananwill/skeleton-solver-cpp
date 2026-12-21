#include "fp_guard.h"

#include "split_events.h"

#include "collision_event.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "geometry_roles.h"
#include "ray.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "solver_state.h"
#include "split_offset.h"
#include "split_validation.h"
#include "step_failure.h"
#include "vector_math.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
using split_outcome = step_result<std::optional<collision_event>>;
enum class strike_mode { direct, incenter };

struct split_attempt
{
    strike_mode mode{};
    std::optional<split_offset> offset;
};

[[nodiscard]] split_outcome make_no_split();
[[nodiscard]] bool is_settled(split_outcome outcome);
[[nodiscard]] bool is_behind_wall(graph const& solved, edge_id instigator, exterior_id wall);
[[nodiscard]] bool is_wall_or_parent_accepted(solver_state const& state, edge_id instigator, exterior_id wall);
[[nodiscard]] bool reaches_supporting_line(ray_intersection met, coaxiality_floor_length lane);
[[nodiscard]] std::optional<ray_intersection> intersect_supporting_line(solver_state const& state,
                                                                        instigator_id instigator, exterior_id wall);
[[nodiscard]] std::optional<wavefront_segment> find_struck_segment(solver_state const& state, instigator_id instigator,
                                                                   std::span<wavefront_segment const> validating,
                                                                   strike_mode mode);
[[nodiscard]] split_outcome make_validated_split(solver_state const& state, instigator_id instigator, exterior_id wall,
                                                 split_attempt attempt);
[[nodiscard]] collision_event make_split_event(split_offset offset, instigator_id instigator, exterior_id wall,
                                               wavefront_segment struck);
[[nodiscard]] split_outcome make_incenter_split(solver_state const& state, instigator_id instigator, exterior_id wall);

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
    bool const is_blocked = is_wall_or_parent_accepted(state, pair.instigator.value, wall)
                            || is_behind_wall(solved, pair.instigator.value, wall);
    if (is_blocked)
    {
        return make_no_split();
    }
    return make_incenter_split(state, pair.instigator, wall);
}

split_outcome make_split_from_wall(solver_state const& state, instigator_id instigator, exterior_id wall)
{
    std::optional<ray_intersection> const forward = intersect_supporting_line(state, instigator, wall);
    bool const is_blocked = !forward.has_value() || is_behind_wall(state.graph, instigator.value, wall);
    if (is_blocked)
    {
        return make_no_split();
    }
    split_outcome const direct = make_validated_split(
        state, instigator, wall,
        split_attempt{.mode = strike_mode::direct,
                      .offset = find_offset_by_direct_strike(state, instigator.value, wall, *forward)});
    if (is_settled(direct))
    {
        return direct;
    }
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

std::optional<ray_intersection> intersect_supporting_line(solver_state const& state, instigator_id instigator,
                                                          exterior_id wall)
{
    graph const& solved = state.graph;
    ray const instigator_ray = make_edge_ray(solved, instigator.value);
    ray const wall_ray = make_edge_ray(solved, to_edge_id(wall));
    ray const reversed_wall_ray{.source = wall_ray.source, .basis = ray_basis{negate(wall_ray.basis.value)}};
    coaxiality_floor_length const lane = state.tolerances.lane;
    sine_bar const resolution = state.tolerances.resolution;
    ray_intersection const forward = intersect_rays(instigator_ray, wall_ray, lane, resolution);
    ray_intersection const reversed = intersect_rays(instigator_ray, reversed_wall_ray, lane, resolution);
    bool const reaches = reaches_supporting_line(forward, lane) || reaches_supporting_line(reversed, lane);
    // The reversed ray only establishes reachability because the forward ray owns both travel and kind.
    return reaches ? std::optional<ray_intersection>{forward} : std::nullopt;
}

split_outcome make_no_split()
{
    return std::optional<collision_event>{};
}

bool is_settled(split_outcome outcome)
{
    if (std::holds_alternative<step_failure_kind>(outcome))
    {
        return true;
    }
    return std::get<std::optional<collision_event>>(outcome).has_value();
}

bool is_behind_wall(graph const& solved, edge_id instigator, exterior_id wall)
{
    return cross(get_edge(solved, instigator).basis, get_edge(solved, to_edge_id(wall)).basis) > 0;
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

std::optional<wavefront_segment> find_struck_segment(solver_state const& state, instigator_id instigator,
                                                     std::span<wavefront_segment const> validating, strike_mode mode)
{
    if (validating.empty())
    {
        return std::nullopt;
    }
    if (mode == strike_mode::direct)
    {
        return validating.front();
    }
    std::span<wavefront_segment const>::iterator const struck =
        std::ranges::find_if_not(validating, [&state, instigator](wavefront_segment segment) {
            return is_refused_by_neighbours(state, instigator, segment);
        });
    return struck == validating.end() ? std::nullopt : std::optional<wavefront_segment>{*struck};
}

collision_event make_split_event(split_offset offset, instigator_id instigator, exterior_id wall,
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
    return make_validated_split(state, instigator, wall,
                                split_attempt{.mode = strike_mode::incenter,
                                              .offset = find_offset_via_incenter(state, instigator.value, wall)});
}

split_outcome make_validated_split(solver_state const& state, instigator_id instigator, exterior_id wall,
                                   split_attempt attempt)
{
    if (!attempt.offset.has_value())
    {
        return make_no_split();
    }
    step_result<std::vector<wavefront_segment>> const validating =
        find_validating_segments(state, instigator, wall, attempt.offset->at);
    if (std::holds_alternative<step_failure_kind>(validating))
    {
        return std::get<step_failure_kind>(validating);
    }
    std::optional<wavefront_segment> const struck =
        find_struck_segment(state, instigator, std::get<std::vector<wavefront_segment>>(validating), attempt.mode);
    if (!struck.has_value())
    {
        return make_no_split();
    }
    return std::optional<collision_event>{make_split_event(*attempt.offset, instigator, wall, *struck)};
}
}

#include "fp_guard_end.h"
