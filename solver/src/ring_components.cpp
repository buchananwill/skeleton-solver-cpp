#include "fp_guard.h"

#include "ring_components.h"

#include "arrivals.h"
#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "loop_crossing.h"
#include "membership.h"
#include "planar_geometry.h"
#include "ring.h"
#include "segment.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "split_validation.h"
#include "step_failure.h"
#include "tolerances.h"
#include "wavefront_member.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
using ring_place = strong_value<struct ring_place_tag, std::size_t>;   // an index into the step's rings
using outer_place = strong_value<struct outer_place_tag, std::size_t>; // an index into the placed rings

struct placed_ring
{
    ring_place ring;
    measured_ring measured;
};

[[nodiscard]] vector2 find_ring_vertex(solver_state const& state, edge_id bisector, layer_reading const& at);
[[nodiscard]] bool is_corridor(wavefront_ring const& ring);
[[nodiscard]] bool is_outer(placed_ring const& entry);
[[nodiscard]] std::optional<step_failure_kind> find_placing_failure(solver_state const& state,
                                                                    measured_ring const& measured);
[[nodiscard]] step_result<std::vector<placed_ring>>
place_rings(solver_state const& state, std::span<wavefront_ring const> rings, layer_reading const& at);
[[nodiscard]] std::vector<outer_place> find_outer_rings(std::span<placed_ring const> placed);
[[nodiscard]] std::vector<ring_place> find_founders(std::span<wavefront_ring const> rings,
                                                    std::span<placed_ring const> placed,
                                                    std::span<outer_place const> outers);
[[nodiscard]] vector2 find_witness(graph const& solved, wavefront_ring const& ring);
[[nodiscard]] bool is_beside_polygon(vector2 witness, std::span<vector2 const> polygon, perceptual_floor_length floor);
[[nodiscard]] step_result<outer_place> find_container(solver_state const& state, vector2 witness,
                                                      std::span<placed_ring const> placed,
                                                      std::span<outer_place const> outers);
[[nodiscard]] ring_component& get_founded_component(std::span<ring_component> components,
                                                    std::span<ring_place const> founders, ring_place founder);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(ring_components_avoids_fusion)

vector2 find_wavefront_vertex(solver_state const& state, edge_id bisector, layer_time time)
{
    exterior_id const parent = get_clockwise_parent(state.graph, bisector);
    double const local_time = time.value - get_time(make_birth_arrival(state.graph, bisector));
    return make_vertex_at_offset(state.graph, bisector, get_wall_basis(state.graph, parent),
                                 perpendicular_distance{local_time * get_weight(state.graph, parent)});
}

vector2 find_ring_vertex(solver_state const& state, edge_id bisector, layer_reading const& at)
{
    if (contains_value(at.newborn.value, bisector))
    {
        return get_source_position(state.graph, bisector);
    }
    return find_wavefront_vertex(state, bisector, at.time);
}

std::vector<vector2> find_ring_polygon(solver_state const& state, wavefront_ring const& ring, layer_reading const& at)
{
    std::vector<vector2> polygon;
    polygon.reserve(ring.value.size());
    for (edge_id const bisector : ring.value)
    {
        polygon.push_back(find_ring_vertex(state, bisector, at));
    }
    return polygon;
}

measured_ring measure_ring_area(solver_state const& state, wavefront_ring const& ring, layer_reading const& at)
{
    std::vector<vector2> polygon = find_ring_polygon(state, ring, at);
    double const area = compute_signed_area(polygon);
    double const bar = compute_degenerate_area_bar(state.tolerances.floor, compute_ring_perimeter(polygon));
    // Not `<`: a NaN area is degenerate, unlike node 6's is_degenerate_ring (node 8 25).
    bool const is_degenerate = !(std::fabs(area) > bar);
    return measured_ring{.polygon = std::move(polygon), .area = area, .is_degenerate = is_degenerate};
}

bool is_corridor(wavefront_ring const& ring)
{
    return ring.value.size() == 2;
}

bool is_outer(placed_ring const& entry)
{
    return entry.measured.area < 0;
}

std::optional<step_failure_kind> find_placing_failure(solver_state const& state, measured_ring const& measured)
{
    if (find_first_crossing(measured.polygon, state.tolerances.floor).has_value())
    {
        return step_failure_kind::ring_crosses_itself;
    }
    if (measured.is_degenerate)
    {
        return step_failure_kind::ring_without_area;
    }
    return std::nullopt;
}

step_result<std::vector<placed_ring>> place_rings(solver_state const& state, std::span<wavefront_ring const> rings,
                                                  layer_reading const& at)
{
    std::vector<placed_ring> placed;
    for (std::size_t index = 0; index < rings.size(); ++index)
    {
        if (is_corridor(rings[index]))
        {
            continue;
        }
        measured_ring measured = measure_ring_area(state, rings[index], at);
        std::optional<step_failure_kind> const failure = find_placing_failure(state, measured);
        if (failure.has_value())
        {
            return *failure;
        }
        placed.push_back(placed_ring{.ring = ring_place{index}, .measured = std::move(measured)});
    }
    return placed;
}

std::vector<outer_place> find_outer_rings(std::span<placed_ring const> placed)
{
    std::vector<outer_place> outers;
    for (std::size_t index = 0; index < placed.size(); ++index)
    {
        if (is_outer(placed[index]))
        {
            outers.push_back(outer_place{index});
        }
    }
    return outers;
}

std::vector<ring_place> find_founders(std::span<wavefront_ring const> rings, std::span<placed_ring const> placed,
                                      std::span<outer_place const> outers)
{
    std::vector<ring_place> founders;
    for (std::size_t index = 0; index < rings.size(); ++index)
    {
        bool const founds_component =
            is_corridor(rings[index]) || std::ranges::find(outers, ring_place{index}, [placed](outer_place outer) {
                                             return placed[outer.value].ring;
                                         }) != outers.end();
        if (founds_component)
        {
            founders.push_back(ring_place{index});
        }
    }
    return founders;
}

// An inner ring holds only hole edges, so its witness is a vertex of a hole the ring encloses.
vector2 find_witness(graph const& solved, wavefront_ring const& ring)
{
    return get_source_position(solved, to_edge_id(get_clockwise_parent(solved, ring.value.front())));
}

bool is_beside_polygon(vector2 witness, std::span<vector2 const> polygon, perceptual_floor_length floor)
{
    for (std::size_t index = 0; index < polygon.size(); ++index)
    {
        segment const edge = get_ring_edge(polygon, index);
        if (compute_distance_to_segment(witness, edge) < floor.value)
        {
            return true;
        }
    }
    return false;
}

step_result<outer_place> find_container(solver_state const& state, vector2 witness, std::span<placed_ring const> placed,
                                        std::span<outer_place const> outers)
{
    std::optional<outer_place> container;
    for (outer_place const place : outers)
    {
        measured_ring const& outer = placed[place.value].measured;
        if (is_beside_polygon(witness, outer.polygon, state.tolerances.floor))
        {
            return step_failure_kind::witness_beside_outer_ring;
        }
        bool const is_least =
            !container.has_value() || std::fabs(outer.area) < std::fabs(placed[container->value].measured.area);
        if (is_point_in_polygon(witness, outer.polygon) && is_least)
        {
            container = place;
        }
    }
    if (!container.has_value())
    {
        return step_failure_kind::witness_in_no_outer_ring;
    }
    return *container;
}

ring_component& get_founded_component(std::span<ring_component> components, std::span<ring_place const> founders,
                                      ring_place founder)
{
    auto const position =
        static_cast<std::size_t>(std::ranges::distance(founders.begin(), std::ranges::find(founders, founder)));
    return components[position];
}

step_result<std::vector<ring_component>>
find_ring_components(solver_state const& state, std::span<wavefront_ring const> rings, layer_reading const& at)
{
    step_result<std::vector<placed_ring>> const placing = place_rings(state, rings, at);
    if (std::holds_alternative<step_failure_kind>(placing))
    {
        return std::get<step_failure_kind>(placing);
    }
    auto const& placed = std::get<std::vector<placed_ring>>(placing);
    std::vector<outer_place> const outers = find_outer_rings(placed);
    std::vector<ring_place> const founders = find_founders(rings, placed, outers);
    std::vector<ring_component> components;
    for (ring_place const founder : founders)
    {
        components.push_back(ring_component{.outer = rings[founder.value], .inner = {}});
    }
    for (auto const& entry : placed)
    {
        if (is_outer(entry))
        {
            continue;
        }
        step_result<outer_place> const container =
            find_container(state, find_witness(state.graph, rings[entry.ring.value]), placed, outers);
        if (std::holds_alternative<step_failure_kind>(container))
        {
            return std::get<step_failure_kind>(container);
        }
        ring_place const founder = placed[std::get<outer_place>(container).value].ring;
        get_founded_component(components, founders, founder).inner.push_back(rings[entry.ring.value]);
    }
    return components;
}
}

#include "fp_guard_end.h"
