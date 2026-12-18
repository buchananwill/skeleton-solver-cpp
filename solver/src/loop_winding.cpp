#include "fp_guard.h"

#include "loop_winding.h"

#include "boundary_settings.h"
#include "canonicalisation.h"
#include "loop_maps.h"
#include "loop_relations.h"
#include "planar_geometry.h"
#include "refusal.h"
#include "ring.h"
#include "skeleton_solver/canonical_polygon.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"
#include "skeleton_solver/winding_policy.h"
#include "weight_door.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
struct winding_loop
{
    std::vector<vector2> ring;
    wound_loop record;
    removed_vertex_count removed;
};

[[nodiscard]] winding_loop canonicalise_loop(std::span<vector2 const> unit_ring, std::span<double const> door_weights,
                                             noise_floor_length floor);
[[nodiscard]] std::vector<double> remap_weights(std::span<double const> weights,
                                                std::span<std::optional<canonical_vertex_index> const> index_remap);
[[nodiscard]] std::vector<double> reverse_weights(std::span<double const> weights);
void reverse_winding(winding_loop& current);
// Reverses a loop wound the other way under `normalise`, and refuses it under `as_given` where there are holes.
[[nodiscard]] std::optional<input_refusal> wind_loop(winding_loop& current, loop_index loop, boundary_settings settings,
                                                     loop_set set);
[[nodiscard]] input_refusal make_winding_refusal(std::span<vector2 const> ring, loop_index loop,
                                                 perceptual_floor_length floor);
[[nodiscard]] diagnostic make_diagnostic(diagnostic_kind kind, std::string_view sentence);

loop_set find_loop_set(std::size_t loop_count)
{
    return loop_count > 1 ? loop_set::holed : loop_set::single;
}

wound_outcome wind_loops(std::span<std::vector<vector2> const> unit_loops,
                         std::span<std::vector<double> const> door_weights, boundary_settings settings)
{
    loop_set const set = find_loop_set(unit_loops.size());
    wound_loops wound;
    wound.rings.reserve(unit_loops.size());
    wound.loops.reserve(unit_loops.size());
    for (std::size_t at = 0; at < unit_loops.size(); ++at)
    {
        winding_loop current = canonicalise_loop(unit_loops[at], door_weights[at], settings.noise_floor);
        if (current.removed.value > 0)
        {
            wound.diagnostics.push_back(make_diagnostic(diagnostic_kind::vertices_canonicalised,
                                                        "Vertices too near a straight line were removed."));
        }
        std::optional<input_refusal> refusal = wind_loop(current, loop_index{static_cast<int>(at)}, settings, set);
        if (refusal)
        {
            return *std::move(refusal);
        }
        if (current.record.reversal == winding_reversal::reversed)
        {
            wound.diagnostics.push_back(
                make_diagnostic(diagnostic_kind::winding_normalised, "A loop was reversed to the winding it needs."));
        }
        wound.rings.push_back(std::move(current.ring));
        wound.loops.push_back(std::move(current.record));
    }
    return wound;
}

winding_loop canonicalise_loop(std::span<vector2 const> unit_ring, std::span<double const> door_weights,
                               noise_floor_length floor)
{
    canonical_polygon canonical = canonicalise_polygon(unit_ring, floor, find_weight_change_vertices(door_weights));
    std::vector<double> weights = remap_weights(door_weights, canonical.index_remap);
    return winding_loop{.ring = std::move(canonical.vertices),
                        .record = {.weights = std::move(weights),
                                   .index_remap = std::move(canonical.index_remap),
                                   .reversal = winding_reversal::kept},
                        .removed = canonical.removed};
}

// remapWeightsThroughCanonicalisation: a survivor takes the weight of the edge it starts.
std::vector<double> remap_weights(std::span<double const> weights,
                                  std::span<std::optional<canonical_vertex_index> const> index_remap)
{
    std::vector<double> remapped;
    remapped.reserve(index_remap.size());
    for (std::size_t at = 0; at < index_remap.size(); ++at)
    {
        if (index_remap[at])
        {
            remapped.push_back(weights[at]);
        }
    }
    return remapped;
}

// reverseWeights
std::vector<double> reverse_weights(std::span<double const> weights)
{
    ring_size const count{weights.size()};
    std::vector<double> reversed;
    reversed.reserve(weights.size());
    for (std::size_t at = 0; at < weights.size(); ++at)
    {
        reversed.push_back(weights[mirror_edge_index(at, count)]);
    }
    return reversed;
}

void reverse_winding(winding_loop& current)
{
    std::ranges::reverse(current.ring);
    current.record.weights = reverse_weights(current.record.weights);
    current.record.reversal = winding_reversal::reversed;
}

std::optional<input_refusal> wind_loop(winding_loop& current, loop_index loop, boundary_settings settings, loop_set set)
{
    bool const wants_clockwise = loop.value == 0;
    if (is_clockwise(current.ring) == wants_clockwise)
    {
        return std::nullopt;
    }
    if (settings.winding == winding_policy::normalise)
    {
        reverse_winding(current);
        return std::nullopt;
    }
    if (set == loop_set::single)
    {
        return std::nullopt;
    }
    return make_winding_refusal(current.ring, loop, settings.perceptual_floor);
}

// Under as_given a sliver hole is degenerate before it is mis-wound, as its sign cannot be trusted.
input_refusal make_winding_refusal(std::span<vector2 const> ring, loop_index loop, perceptual_floor_length floor)
{
    bool const is_degenerate_hole = loop.value > 0 && is_degenerate_ring(ring, floor);
    refusal_kind const kind = is_degenerate_hole ? refusal_kind::loop_conflict : refusal_kind::mis_wound_loop;
    return make_refusal(kind, {.loop = loop, .index = std::nullopt});
}

diagnostic make_diagnostic(diagnostic_kind kind, std::string_view sentence)
{
    return diagnostic{.kind = kind, .detail = std::string{sentence}, .causality = std::nullopt};
}
}

#include "fp_guard_end.h"
