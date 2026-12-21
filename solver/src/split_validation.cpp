#include "fp_guard.h"

#include "split_validation.h"

#include "arrival.h"
#include "arrivals.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "ray.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "step_failure.h"
#include "tolerance_constants.h"
#include "vector_math.h"
#include "wall_queries.h"
#include "wavefront_link_types.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <optional>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
struct strike_terms
{
    ray instigator_ray;
    wall_basis basis;
    edge_weight weight;
    arrival at;
    double time{};
};

[[nodiscard]] std::optional<edge_id> find_sound_end(solver_state const& state, linked_segment segment);
[[nodiscard]] bool is_in_step(solver_state const& state, segment_from_id from);
[[nodiscard]] bool is_not_yet_born(strike_terms terms, arrival birth);
[[nodiscard]] vector2 find_end_vertex(graph const& solved, strike_terms terms, edge_id end, double local_time);
[[nodiscard]] bool does_end_converge(solver_state const& state, strike_terms terms, ray end);
[[nodiscard]] bool does_segment_validate(solver_state const& state, strike_terms terms, wavefront_segment segment);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(split_validation_avoids_fusion)

vector2 make_vertex_at_offset(graph const& solved, edge_id bisector, wall_basis wall, perpendicular_distance offset)
{
    ray const along = make_edge_ray(solved, bisector);
    double const travel = project_from_perpendicular(bisector_basis{along.basis.value}, wall, offset);
    return position_along_ray(along, ray_distance{travel});
}

step_result<std::vector<wavefront_segment>>
find_validating_segments(solver_state const& state, instigator_id instigator, exterior_id wall, arrival at)
{
    strike_terms const terms{.instigator_ray = make_edge_ray(state.graph, instigator.value),
                             .basis = get_wall_basis(state.graph, wall),
                             .weight = edge_weight{get_weight(state.graph, wall)},
                             .at = at,
                             .time = get_time(at)};
    std::vector<linked_segment> const linked = find_linked_segments(state, wall);
    std::vector<wavefront_segment> segments;
    for (auto const& link : linked)
    {
        std::optional<edge_id> const end = find_sound_end(state, link);
        if (!end.has_value())
        {
            return step_failure_kind::broken_wavefront_link;
        }
        segments.push_back(wavefront_segment{.wall = wall, .from = link.from, .to = segment_to_id{*end}});
    }
    std::vector<wavefront_segment> validating;
    // A loop, not `copy_if`: the predicate does floating-point arithmetic, which stays out of a standard algorithm.
    for (wavefront_segment const& segment : segments)
    {
        if (is_in_step(state, segment.from) && does_segment_validate(state, terms, segment))
        {
            validating.push_back(segment);
        }
    }
    return validating;
}

std::optional<edge_id> find_sound_end(solver_state const& state, linked_segment segment)
{
    std::optional<wavefront_member> const& link = segment.to.value;
    bool const has_edge = link.has_value() && std::holds_alternative<edge_id>(*link);
    if (!has_edge)
    {
        return std::nullopt;
    }
    edge_id const end = std::get<edge_id>(*link);
    return is_live_bisector(state, end) ? std::optional<edge_id>{end} : std::nullopt;
}

bool is_in_step(solver_state const& state, segment_from_id from)
{
    return state.step_members.empty() || std::ranges::find(state.step_members, from.value) != state.step_members.end();
}

bool is_not_yet_born(strike_terms terms, arrival birth)
{
    return compare_arrivals(terms.at, birth, simultaneity_window_length{held_simultaneity_window})
           == arrival_order::earlier;
}

vector2 find_end_vertex(graph const& solved, strike_terms terms, edge_id end, double local_time)
{
    return make_vertex_at_offset(solved, end, terms.basis, perpendicular_distance{local_time * terms.weight.value});
}

bool does_end_converge(solver_state const& state, strike_terms terms, ray end)
{
    ray_intersection const met =
        intersect_rays(terms.instigator_ray, end, state.tolerances.lane, state.tolerances.resolution);
    return met.kind == intersection_kind::converging;
}

bool does_segment_validate(solver_state const& state, strike_terms terms, wavefront_segment segment)
{
    arrival const widdershins_birth = make_birth_arrival(state.graph, segment.from.value);
    arrival const clockwise_birth = make_birth_arrival(state.graph, segment.to.value);
    double const clockwise_time = terms.time - get_time(clockwise_birth);
    double const widdershins_time = terms.time - get_time(widdershins_birth);
    bool const is_unborn = is_not_yet_born(terms, clockwise_birth) || is_not_yet_born(terms, widdershins_birth);
    if (is_unborn)
    {
        return false;
    }
    vector2 const clockwise_vertex = find_end_vertex(state.graph, terms, segment.to.value, clockwise_time);
    vector2 const widdershins_vertex = find_end_vertex(state.graph, terms, segment.from.value, widdershins_time);
    ray const clockwise_ray{.source = ray_source{clockwise_vertex}, .basis = ray_basis{negate(terms.basis.value)}};
    ray const widdershins_ray{.source = ray_source{widdershins_vertex}, .basis = ray_basis{terms.basis.value}};
    return does_end_converge(state, terms, clockwise_ray) && does_end_converge(state, terms, widdershins_ray);
}
}

#include "fp_guard_end.h"
