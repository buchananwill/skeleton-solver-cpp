#include "fp_guard.h"

#include "weight_door.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "loop_crossing.h"
#include "number_semantics.h"
#include "refusal.h"
#include "ring_index.h"
#include "segment.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"
#include "tolerances.h"
#include "vector_math.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] std::optional<input_refusal> find_weight_count_fault(std::span<std::vector<vector2> const> unit_loops,
                                                                   std::span<caller_loop const> caller_loops);
[[nodiscard]] std::vector<std::vector<double>> resolve_weights(std::span<std::vector<vector2> const> unit_loops,
                                                               std::span<caller_loop const> caller_loops);
[[nodiscard]] std::optional<input_refusal> find_weight_value_fault(std::span<std::vector<double> const> resolved,
                                                                   std::span<caller_loop const> caller_loops);
[[nodiscard]] std::vector<double> concatenate_weights(std::span<std::vector<double> const> resolved);
[[nodiscard]] std::optional<input_vertex_index> find_cornerless_change(std::span<vector2 const> ring,
                                                                       std::span<double const> weights,
                                                                       perceptual_floor_length floor, double slowest);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(weight_door_avoids_fusion)

door_outcome pass_weight_door(std::span<std::vector<vector2> const> unit_loops,
                              std::span<caller_loop const> caller_loops, perceptual_floor_length floor)
{
    std::optional<input_refusal> fault = find_weight_count_fault(unit_loops, caller_loops);
    if (fault)
    {
        return *std::move(fault);
    }
    std::vector<std::vector<double>> resolved = resolve_weights(unit_loops, caller_loops);
    fault = find_weight_value_fault(resolved, caller_loops);
    if (fault)
    {
        return *std::move(fault);
    }
    std::vector<double> const every = concatenate_weights(resolved);
    double const slowest = minimum_of(every);
    if (maximum_of(every) / slowest > compute_max_weight_ratio(floor))
    {
        return make_refusal(refusal_kind::weight_ratio);
    }
    for (std::size_t at = 0; at < unit_loops.size(); ++at)
    {
        std::optional<input_vertex_index> const vertex =
            find_cornerless_change(unit_loops[at], resolved[at], floor, slowest);
        if (vertex)
        {
            return make_refusal(refusal_kind::weight_change_without_corner,
                                {.loop = caller_loops[at].loop, .index = *vertex});
        }
    }
    for (auto& weights : resolved)
    {
        for (auto& weight : weights)
        {
            weight = weight / slowest;
        }
    }
    return resolved;
}

std::vector<input_vertex_index> find_weight_change_vertices(std::span<double const> weights)
{
    std::vector<input_vertex_index> pinned;
    for (std::size_t at = 0; at < weights.size(); ++at)
    {
        if (weights[get_previous_index(at, weights.size())] != weights[at])
        {
            pinned.emplace_back(static_cast<int>(at));
        }
    }
    return pinned;
}

std::optional<input_refusal> find_weight_count_fault(std::span<std::vector<vector2> const> unit_loops,
                                                     std::span<caller_loop const> caller_loops)
{
    for (std::size_t at = 0; at < unit_loops.size(); ++at)
    {
        caller_loop const given = caller_loops[at];
        bool const is_miscounted = !given.weights.empty() && given.weights.size() != unit_loops[at].size();
        if (is_miscounted)
        {
            return make_refusal(refusal_kind::weight_count, {.loop = given.loop, .index = std::nullopt});
        }
    }
    return std::nullopt;
}

std::vector<std::vector<double>> resolve_weights(std::span<std::vector<vector2> const> unit_loops,
                                                 std::span<caller_loop const> caller_loops)
{
    std::vector<std::vector<double>> resolved;
    resolved.reserve(unit_loops.size());
    for (std::size_t at = 0; at < unit_loops.size(); ++at)
    {
        std::span<double const> const given = caller_loops[at].weights;
        if (given.empty())
        {
            resolved.emplace_back(unit_loops[at].size(), 1.0);
        }
        else
        {
            resolved.emplace_back(given.begin(), given.end());
        }
    }
    return resolved;
}

std::optional<input_refusal> find_weight_value_fault(std::span<std::vector<double> const> resolved,
                                                     std::span<caller_loop const> caller_loops)
{
    for (std::size_t at = 0; at < resolved.size(); ++at)
    {
        auto const found =
            std::ranges::find_if(resolved[at], [](double weight) { return !is_finite(weight) || weight <= 0; });
        if (found != resolved[at].end())
        {
            input_edge_index const edge{static_cast<int>(found - resolved[at].begin())};
            return make_refusal(refusal_kind::weight_not_finite_positive,
                                {.loop = caller_loops[at].loop, .index = edge});
        }
    }
    return std::nullopt;
}

std::vector<double> concatenate_weights(std::span<std::vector<double> const> resolved)
{
    std::vector<double> every;
    for (auto const& weights : resolved)
    {
        every.insert(every.end(), weights.begin(), weights.end());
    }
    return every;
}

// assertWeightsChangeOnlyAtVisibleCorners, on the weights as the caller gave them.
std::optional<input_vertex_index> find_cornerless_change(std::span<vector2 const> ring, std::span<double const> weights,
                                                         perceptual_floor_length floor, double slowest)
{
    std::size_t const count = ring.size();
    for (std::size_t at = 0; at < count; ++at)
    {
        std::size_t const previous = get_previous_index(at, count);
        double const incoming_weight = weights[previous];
        double const outgoing_weight = weights[at];
        if (incoming_weight == outgoing_weight)
        {
            continue;
        }
        segment const outgoing_edge = get_ring_edge(ring, at);
        segment const incoming_edge = get_ring_edge(ring, previous);
        vector2 const outgoing = make_basis(outgoing_edge);
        vector2 const incoming = make_basis(incoming_edge);
        double const turn_sine = std::fabs(cross(outgoing, incoming));
        sine_bar const bar = compute_min_weight_turn_sine(
            floor, weight_difference{std::fabs(incoming_weight - outgoing_weight) / slowest});
        if (turn_sine < bar.value)
        {
            return input_vertex_index{static_cast<int>(at)};
        }
    }
    return std::nullopt;
}
}

#include "fp_guard_end.h"
