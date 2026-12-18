#include "fp_guard.h"

#include "boundary.h"

#include "boundary_settings.h"
#include "fp_environment.h"
#include "input_checks.h"
#include "loop_maps.h"
#include "loop_relations.h"
#include "loop_winding.h"
#include "outline_rules.h"
#include "refusal.h"
#include "skeleton_normalisation.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/loop_map.h"
#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/solve_options.h"
#include "skeleton_solver/vector2.h"
#include "weight_door.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] boundary_outcome prepare_loops(std::span<caller_loop const> caller_loops, boundary_settings settings);
[[nodiscard]] std::optional<input_refusal> find_relation_refusal(std::span<std::vector<vector2> const> rings,
                                                                 perceptual_floor_length floor);
[[nodiscard]] prepared_boundary assemble_boundary(wound_loops wound, normalisation across,
                                                  perceptual_floor_length floor);
[[nodiscard]] bool is_one_point(std::span<caller_loop const> caller_loops);
[[nodiscard]] std::optional<input_refusal> find_prepared_refusal(prepared_boundary const& prepared,
                                                                 std::span<caller_loop const> caller_loops);

boundary_outcome prepare_boundary(std::span<vector2 const> outline, solve_options options)
{
    if (!is_fp_environment_supported())
    {
        return make_refusal(refusal_kind::unsupported_floating_point_environment);
    }
    boundary_settings const settings = resolve_settings(options);
    if (!has_valid_floors(settings))
    {
        return make_refusal(refusal_kind::invalid_option);
    }
    if (!is_within_input_bounds(outline, options.holes))
    {
        return make_refusal(refusal_kind::input_too_large);
    }
    std::vector<caller_loop> const caller_loops = list_caller_loops(outline, options);
    std::optional<input_refusal> unsolvable_refusal = find_unsolvable_loop_refusal(caller_loops);
    if (unsolvable_refusal)
    {
        return *std::move(unsolvable_refusal);
    }
    boundary_outcome outcome = prepare_loops(caller_loops, settings);
    if (std::holds_alternative<input_refusal>(outcome))
    {
        return outcome;
    }
    std::optional<input_refusal> refusal = find_prepared_refusal(std::get<prepared_boundary>(outcome), caller_loops);
    if (refusal)
    {
        return *std::move(refusal);
    }
    return outcome;
}

// prepareBoundary
boundary_outcome prepare_loops(std::span<caller_loop const> caller_loops, boundary_settings settings)
{
    std::vector<std::span<vector2 const>> rings;
    rings.reserve(caller_loops.size());
    std::ranges::transform(caller_loops, std::back_inserter(rings), &caller_loop::vertices);
    normalisation const across = make_normalisation(rings);
    std::vector<std::vector<vector2>> unit_loops;
    unit_loops.reserve(rings.size());
    std::ranges::transform(rings, std::back_inserter(unit_loops),
                           [across](std::span<vector2 const> ring) { return normalise_ring(ring, across); });

    door_outcome door = pass_weight_door(unit_loops, caller_loops, settings.perceptual_floor);
    if (std::holds_alternative<input_refusal>(door))
    {
        return std::get<input_refusal>(std::move(door));
    }
    wound_outcome outcome = wind_loops(unit_loops, std::get<divided_weights>(door), settings);
    if (std::holds_alternative<input_refusal>(outcome))
    {
        return std::get<input_refusal>(std::move(outcome));
    }
    wound_loops wound = std::get<wound_loops>(std::move(outcome));
    std::optional<input_refusal> refusal = find_relation_refusal(wound.rings, settings.perceptual_floor);
    if (refusal)
    {
        return *std::move(refusal);
    }
    return assemble_boundary(std::move(wound), across, settings.perceptual_floor);
}

std::optional<input_refusal> find_relation_refusal(std::span<std::vector<vector2> const> rings,
                                                   perceptual_floor_length floor)
{
    if (find_loop_set(rings.size()) == loop_set::single)
    {
        return std::nullopt;
    }
    std::optional<loop_conflict> const conflict = find_loop_conflict(rings, floor);
    if (!conflict)
    {
        return std::nullopt;
    }
    return make_refusal(refusal_kind::loop_conflict, {.loop = conflict->loops.front(), .index = std::nullopt});
}

prepared_boundary assemble_boundary(wound_loops wound, normalisation across, perceptual_floor_length floor)
{
    std::vector<loop> table = build_loop_table(wound.rings);
    std::vector<loop_map> loop_maps;
    std::vector<vector2> vertices;
    std::vector<double> weights;
    loop_maps.reserve(wound.rings.size());
    for (std::size_t at = 0; at < wound.rings.size(); ++at)
    {
        wound_loop const& current = wound.loops[at];
        loop_maps.push_back(build_loop_map(current.index_remap, table[at].count, table[at].start, current.reversal));
        vertices.insert(vertices.end(), wound.rings[at].begin(), wound.rings[at].end());
        weights.insert(weights.end(), current.weights.begin(), current.weights.end());
    }
    return prepared_boundary{.normalisation = across,
                             .loops = std::move(table),
                             .loop_maps = std::move(loop_maps),
                             .vertices = std::move(vertices),
                             .weights = std::move(weights),
                             .diagnostics = std::move(wound.diagnostics),
                             .perceptual_floor = floor};
}

// A side of zero, found with no arithmetic.
bool is_one_point(std::span<caller_loop const> caller_loops)
{
    vector2 const first = caller_loops.front().vertices.front();
    return std::ranges::all_of(caller_loops, [first](caller_loop given) {
        return std::ranges::all_of(given.vertices,
                                   [first](vector2 vertex) { return vertex.x == first.x && vertex.y == first.y; });
    });
}

// The library's own refusals of what upstream prepares: DIFF-68, then the outline rules.
std::optional<input_refusal> find_prepared_refusal(prepared_boundary const& prepared,
                                                   std::span<caller_loop const> caller_loops)
{
    bool const is_beyond_scaling = prepared.normalisation.degenerate_extent && !is_one_point(caller_loops);
    if (is_beyond_scaling)
    {
        return make_refusal(refusal_kind::extent_out_of_range);
    }
    if (find_loop_set(prepared.loops.size()) == loop_set::holed)
    {
        return std::nullopt;
    }
    std::optional<refusal_kind> const kind = find_outline_refusal(prepared.vertices, prepared.perceptual_floor);
    if (!kind)
    {
        return std::nullopt;
    }
    return make_refusal(*kind, {.loop = loop_index{0}, .index = std::nullopt});
}
}

#include "fp_guard_end.h"
