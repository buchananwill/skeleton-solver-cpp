#include "fp_guard.h"

#include "boundary.h"

#include "canonicalisation.h"
#include "fp_environment.h"
#include "loop_maps.h"
#include "loop_relations.h"
#include "number_semantics.h"
#include "outline_rules.h"
#include "planar_geometry.h"
#include "refusal.h"
#include "skeleton_normalisation.h"
#include "skeleton_solver/canonical_polygon.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/hole.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/loop_map.h"
#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/solve_options.h"
#include "skeleton_solver/vector2.h"
#include "skeleton_solver/winding_policy.h"
#include "tolerance_constants.h"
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
// The options with their defaults resolved.
struct boundary_settings
{
    perceptual_floor_length perceptual_floor;
    noise_floor_length noise_floor;
    winding_policy winding{};
};

// One loop after canonicalisation and winding: the ring the solver is given, and how the caller's became it.
struct solved_loop
{
    std::vector<vector2> vertices;
    std::vector<double> weights;
    std::vector<std::optional<canonical_vertex_index>> index_remap; // before any reversal
    removed_vertex_count removed;
    winding_reversal reversal{};
};

struct solved_loops
{
    std::vector<solved_loop> loops;
    std::vector<diagnostic> diagnostics;
};

using solved_outcome = std::variant<solved_loops, input_refusal>;

enum class loop_set { single, holed };

[[nodiscard]] boundary_settings resolve_settings(solve_options options);
[[nodiscard]] bool has_valid_floors(boundary_settings settings);
[[nodiscard]] bool is_within_input_bounds(std::span<vector2 const> outline, std::span<hole const> holes);
[[nodiscard]] std::vector<caller_loop> list_caller_loops(std::span<vector2 const> outline, solve_options options);
[[nodiscard]] std::optional<input_refusal> find_unsolvable_loop(std::span<caller_loop const> caller_loops);
[[nodiscard]] std::optional<input_refusal> find_vertex_fault(caller_loop given);
[[nodiscard]] boundary_outcome prepare_loops(std::span<caller_loop const> caller_loops, boundary_settings settings);
[[nodiscard]] solved_outcome solve_loops(std::span<std::vector<vector2> const> unit_loops,
                                         std::span<std::vector<double> const> door_weights, boundary_settings settings);
[[nodiscard]] solved_loop canonicalise_loop(std::span<vector2 const> unit_ring, std::span<double const> door_weights,
                                            noise_floor_length floor);
[[nodiscard]] std::vector<double> reverse_weights(std::span<double const> weights);
void reverse_winding(solved_loop& solved);
// Reverses a loop wound the other way under `normalise`, and refuses it under `as_given` where there are holes.
[[nodiscard]] std::optional<input_refusal> wind_loop(solved_loop& solved, loop_index loop, boundary_settings settings,
                                                     loop_set loops);
[[nodiscard]] input_refusal refuse_winding(std::span<vector2 const> ring, loop_index loop,
                                           perceptual_floor_length floor);
[[nodiscard]] boundary_outcome assemble_boundary(solved_loops solved, normalisation across,
                                                 perceptual_floor_length floor);
[[nodiscard]] bool is_coincident(std::span<caller_loop const> caller_loops);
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
    std::optional<input_refusal> unsolvable = find_unsolvable_loop(caller_loops);
    if (unsolvable)
    {
        return *std::move(unsolvable);
    }
    boundary_outcome outcome = prepare_loops(caller_loops, settings);
    if (std::holds_alternative<input_refusal>(outcome))
    {
        return outcome;
    }
    std::optional<input_refusal> refused = find_prepared_refusal(std::get<prepared_boundary>(outcome), caller_loops);
    if (refused)
    {
        return *std::move(refused);
    }
    return outcome;
}

bool is_valid_perceptual_floor(perceptual_floor_length floor)
{
    return is_finite(floor.value) && floor.value > 0;
}

boundary_settings resolve_settings(solve_options options)
{
    perceptual_floor_length const floor =
        options.perceptual_floor.value_or(perceptual_floor_length{default_perceptual_floor});
    return boundary_settings{.perceptual_floor = floor,
                             .noise_floor = options.noise_floor.value_or(noise_floor_length{floor.value}),
                             .winding = options.winding};
}

// A noise floor of zero is upstream's exact identity, so it stays valid.
bool has_valid_floors(boundary_settings settings)
{
    return is_valid_perceptual_floor(settings.perceptual_floor) && is_finite(settings.noise_floor.value)
           && settings.noise_floor.value >= 0;
}

// Each count is compared with the room left, so that no sum can wrap.
bool is_within_input_bounds(std::span<vector2 const> outline, std::span<hole const> holes)
{
    bool const is_outline_beyond = holes.size() >= max_input_vertices || outline.size() > max_input_vertices;
    if (is_outline_beyond)
    {
        return false;
    }
    std::size_t room = max_input_vertices - outline.size();
    for (auto const& given : holes)
    {
        if (given.vertices.size() > room)
        {
            return false;
        }
        room -= given.vertices.size();
    }
    return true;
}

std::vector<caller_loop> list_caller_loops(std::span<vector2 const> outline, solve_options options)
{
    std::vector<caller_loop> loops;
    loops.reserve(options.holes.size() + 1);
    loops.push_back(caller_loop{.vertices = outline, .weights = options.weights, .loop = loop_index{0}});
    for (auto const& given : options.holes)
    {
        loop_index const own{static_cast<int>(loops.size())};
        loops.push_back(caller_loop{.vertices = given.vertices, .weights = given.weights, .loop = own});
    }
    return loops;
}

std::optional<input_refusal> find_unsolvable_loop(std::span<caller_loop const> caller_loops)
{
    for (auto const& given : caller_loops)
    {
        std::optional<input_refusal> fault = find_vertex_fault(given);
        if (fault)
        {
            return fault;
        }
    }
    return std::nullopt;
}

std::optional<input_refusal> find_vertex_fault(caller_loop given)
{
    if (given.vertices.size() < 3)
    {
        return make_refusal(refusal_kind::too_few_vertices, {.loop = given.loop, .index = std::nullopt});
    }
    auto const found = std::ranges::find_if(
        given.vertices, [](vector2 vertex) { return !is_finite(vertex.x) || !is_finite(vertex.y); });
    if (found == given.vertices.end())
    {
        return std::nullopt;
    }
    input_vertex_index const vertex{static_cast<int>(found - given.vertices.begin())};
    return make_refusal(refusal_kind::non_finite_vertex, {.loop = given.loop, .index = vertex});
}

// prepareBoundary from its normalisation on.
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
    solved_outcome solved = solve_loops(unit_loops, std::get<std::vector<std::vector<double>>>(door), settings);
    if (std::holds_alternative<input_refusal>(solved))
    {
        return std::get<input_refusal>(std::move(solved));
    }
    return assemble_boundary(std::get<solved_loops>(std::move(solved)), across, settings.perceptual_floor);
}

solved_outcome solve_loops(std::span<std::vector<vector2> const> unit_loops,
                           std::span<std::vector<double> const> door_weights, boundary_settings settings)
{
    loop_set const loops = unit_loops.size() > 1 ? loop_set::holed : loop_set::single;
    solved_loops solved;
    solved.loops.reserve(unit_loops.size());
    for (std::size_t at = 0; at < unit_loops.size(); ++at)
    {
        solved_loop current = canonicalise_loop(unit_loops[at], door_weights[at], settings.noise_floor);
        if (current.removed.value > 0)
        {
            solved.diagnostics.push_back(diagnostic{.kind = diagnostic_kind::vertices_canonicalised,
                                                    .detail = "Vertices too near a straight line were removed.",
                                                    .causality = std::nullopt});
        }
        std::optional<input_refusal> refused = wind_loop(current, loop_index{static_cast<int>(at)}, settings, loops);
        if (refused)
        {
            return *std::move(refused);
        }
        if (current.reversal == winding_reversal::reversed)
        {
            solved.diagnostics.push_back(diagnostic{.kind = diagnostic_kind::winding_normalised,
                                                    .detail = "A loop was reversed to the winding it needs.",
                                                    .causality = std::nullopt});
        }
        solved.loops.push_back(std::move(current));
    }
    return solved;
}

std::optional<input_refusal> wind_loop(solved_loop& solved, loop_index loop, boundary_settings settings, loop_set loops)
{
    bool const wants_clockwise = loop.value == 0;
    if (is_clockwise(solved.vertices) == wants_clockwise)
    {
        return std::nullopt;
    }
    if (settings.winding == winding_policy::normalise)
    {
        reverse_winding(solved);
        return std::nullopt;
    }
    if (loops == loop_set::single)
    {
        return std::nullopt;
    }
    return refuse_winding(solved.vertices, loop, settings.perceptual_floor);
}

solved_loop canonicalise_loop(std::span<vector2 const> unit_ring, std::span<double const> door_weights,
                              noise_floor_length floor)
{
    canonical_polygon canonical = canonicalise_polygon(unit_ring, floor, find_weight_change_vertices(door_weights));
    // remapWeightsThroughCanonicalisation: a survivor takes the weight of the edge it starts.
    std::vector<double> weights;
    weights.reserve(canonical.vertices.size());
    for (std::size_t at = 0; at < canonical.index_remap.size(); ++at)
    {
        if (canonical.index_remap[at])
        {
            weights.push_back(door_weights[at]);
        }
    }
    return solved_loop{.vertices = std::move(canonical.vertices),
                       .weights = std::move(weights),
                       .index_remap = std::move(canonical.index_remap),
                       .removed = canonical.removed,
                       .reversal = winding_reversal::kept};
}

// reverseWeights: reversed edge j is edge (m - 2 - j) mod m, traversed backwards.
std::vector<double> reverse_weights(std::span<double const> weights)
{
    std::size_t const count = weights.size();
    std::vector<double> reversed;
    reversed.reserve(count);
    for (std::size_t at = 0; at < count; ++at)
    {
        reversed.push_back(weights[(2 * count - 2 - at) % count]);
    }
    return reversed;
}

void reverse_winding(solved_loop& solved)
{
    std::ranges::reverse(solved.vertices);
    solved.weights = reverse_weights(solved.weights);
    solved.reversal = winding_reversal::reversed;
}

// Under as_given a sliver hole is degenerate before it is mis-wound, as its sign cannot be trusted.
input_refusal refuse_winding(std::span<vector2 const> ring, loop_index loop, perceptual_floor_length floor)
{
    bool const is_degenerate_hole = loop.value > 0 && is_degenerate_ring(ring, floor);
    refusal_kind const kind = is_degenerate_hole ? refusal_kind::loop_conflict : refusal_kind::mis_wound_loop;
    return make_refusal(kind, {.loop = loop, .index = std::nullopt});
}

// The loop table, the loop maps and, with holes, the loop relations.
boundary_outcome assemble_boundary(solved_loops solved, normalisation across, perceptual_floor_length floor)
{
    std::vector<std::vector<vector2>> rings;
    rings.reserve(solved.loops.size());
    for (auto& current : solved.loops)
    {
        rings.push_back(std::move(current.vertices));
    }
    std::vector<loop> table = build_loop_table(rings);
    std::vector<loop_map> loop_maps;
    std::vector<vector2> vertices;
    std::vector<double> weights;
    loop_maps.reserve(rings.size());
    for (std::size_t at = 0; at < rings.size(); ++at)
    {
        solved_loop const& current = solved.loops[at];
        loop_maps.push_back(build_loop_map(current.index_remap, table[at].count, table[at].start, current.reversal));
        vertices.insert(vertices.end(), rings[at].begin(), rings[at].end());
        weights.insert(weights.end(), current.weights.begin(), current.weights.end());
    }
    if (rings.size() > 1)
    {
        std::optional<loop_conflict> const conflict = find_loop_conflict(rings, floor);
        if (conflict)
        {
            return make_refusal(refusal_kind::loop_conflict, {.loop = conflict->loops.front(), .index = std::nullopt});
        }
    }
    return prepared_boundary{.normalisation = across,
                             .loops = std::move(table),
                             .loop_maps = std::move(loop_maps),
                             .vertices = std::move(vertices),
                             .weights = std::move(weights),
                             .diagnostics = std::move(solved.diagnostics),
                             .perceptual_floor = floor};
}

// Whether every vertex of every loop is one point: a side of zero, found with no arithmetic.
bool is_coincident(std::span<caller_loop const> caller_loops)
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
    bool const is_beyond_scaling = prepared.normalisation.degenerate_extent && !is_coincident(caller_loops);
    if (is_beyond_scaling)
    {
        return make_refusal(refusal_kind::extent_out_of_range);
    }
    if (prepared.loops.size() > 1)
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
