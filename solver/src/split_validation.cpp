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
#include "wavefront_link_types.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <optional>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
// What every segment of the struck wall is judged against.
struct strike_terms
{
    ray instigator_ray;
    wall_basis basis;
    edge_weight weight;
    arrival at;
};

[[nodiscard]] std::optional<edge_id> find_sound_end(solver_state const& state, linked_segment segment);
[[nodiscard]] bool is_in_step(solver_state const& state, segment_from_id from);
[[nodiscard]] bool is_not_yet_born(arrival at, arrival birth);
[[nodiscard]] vector2 find_end_vertex(graph const& solved, strike_terms const& terms, edge_id end, arrival birth);
[[nodiscard]] bool is_converging(solver_state const& state, ray instigator_ray, ray end_ray);
[[nodiscard]] bool does_segment_validate(solver_state const& state, strike_terms const& terms,
                                         wavefront_segment segment);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(split_validation_avoids_fusion)

vector2 make_vertex_at_offset(graph const& solved, edge_id bisector, wall_basis wall, perpendicular_distance offset)
{
    vector2 const basis = get_edge(solved, bisector).basis;
    double const travel = project_from_perpendicular(bisector_basis{basis}, wall, offset);
    return add(get_source_position(solved, bisector), scale(basis, scale_factor{travel}));
}

step_result<std::vector<wavefront_segment>>
find_validating_segments(solver_state const& state, instigator_id instigator, exterior_id wall, arrival at)
{
    strike_terms const terms{.instigator_ray = make_edge_ray(state.graph, instigator.value),
                             .basis = wall_basis{get_edge(state.graph, to_edge_id(wall)).basis},
                             .weight = edge_weight{get_weight(state.graph, wall)},
                             .at = at};
    std::vector<wavefront_segment> validating;
    // A broken link fails the whole call, so judging each segment as it is reached equals judging every one first.
    for (linked_segment const& linked : find_linked_segments(state, wall))
    {
        std::optional<edge_id> const end = find_sound_end(state, linked);
        if (!end.has_value())
        {
            return step_failure_kind::broken_wavefront_link;
        }
        wavefront_segment const segment{.wall = wall, .from = linked.from, .to = segment_to_id{*end}};
        if (is_in_step(state, linked.from) && does_segment_validate(state, terms, segment))
        {
            validating.push_back(segment);
        }
    }
    return validating;
}

std::optional<edge_id> find_sound_end(solver_state const& state, linked_segment segment)
{
    std::optional<wavefront_member> const& link = segment.to.value;
    if (!link.has_value() || !std::holds_alternative<edge_id>(*link))
    {
        return std::nullopt;
    }
    edge_id const end = std::get<edge_id>(*link);
    bool const is_broken = end.value < state.graph.num_exterior_nodes || is_accepted(state, end);
    return is_broken ? std::nullopt : std::optional<edge_id>{end};
}

bool is_in_step(solver_state const& state, segment_from_id from)
{
    return state.step_members.empty() || std::ranges::find(state.step_members, from.value) != state.step_members.end();
}

bool is_not_yet_born(arrival at, arrival birth)
{
    return compare_arrivals(at, birth, simultaneity_window_length{held_simultaneity_window}) == arrival_order::earlier;
}

vector2 find_end_vertex(graph const& solved, strike_terms const& terms, edge_id end, arrival birth)
{
    double const local_time = get_time(terms.at) - get_time(birth);
    return make_vertex_at_offset(solved, end, terms.basis, perpendicular_distance{local_time * terms.weight.value});
}

bool is_converging(solver_state const& state, ray instigator_ray, ray end_ray)
{
    ray_intersection const met =
        intersect_rays(instigator_ray, end_ray, state.tolerances.lane, state.tolerances.resolution);
    return met.kind == intersection_kind::converging;
}

bool does_segment_validate(solver_state const& state, strike_terms const& terms, wavefront_segment segment)
{
    arrival const widdershins_birth = make_birth_arrival(state.graph, segment.from.value);
    arrival const clockwise_birth = make_birth_arrival(state.graph, segment.to.value);
    bool const is_unborn = is_not_yet_born(terms.at, clockwise_birth) || is_not_yet_born(terms.at, widdershins_birth);
    if (is_unborn)
    {
        return false;
    }
    ray const clockwise_ray{.source =
                                ray_source{find_end_vertex(state.graph, terms, segment.to.value, clockwise_birth)},
                            .basis = ray_basis{negate(terms.basis.value)}};
    ray const widdershins_ray{
        .source = ray_source{find_end_vertex(state.graph, terms, segment.from.value, widdershins_birth)},
        .basis = ray_basis{terms.basis.value}};
    return is_converging(state, terms.instigator_ray, clockwise_ray)
           && is_converging(state, terms.instigator_ray, widdershins_ray);
}
}

#include "fp_guard_end.h"
