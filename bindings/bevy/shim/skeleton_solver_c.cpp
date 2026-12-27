#include "skeleton_solver_c.h"

#include "skeleton_solver/canonical_polygon.h"
#include "skeleton_solver/canonicalise_for_solve.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/diagnostic_blocking.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/hole.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/loop_map.h"
#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/normalisation_conversions.h"
#include "skeleton_solver/solve_options.h"
#include "skeleton_solver/solve_result.h"
#include "skeleton_solver/solve_skeleton.h"
#include "skeleton_solver/solve_skeleton_stepped.h"
#include "skeleton_solver/stepped_solve_result.h"
#include "skeleton_solver/vector2.h"
#include "skeleton_solver/version.h"
#include "skeleton_solver/winding_policy.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <numeric>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

static_assert(sizeof(int) == sizeof(std::int32_t));

namespace skeleton_solver::detail::c_interface
{
struct c_loops
{
    std::span<skeleton_solver_vector2 const> vertices;
    std::span<std::size_t const> vertex_counts;
    std::span<double const> weights;
    std::span<std::size_t const> weight_counts;
};

template <typename Target, typename Source>
Target& reinterpreted(Source& source);
template <typename Value>
std::vector<std::span<Value const>> split_loops(std::span<Value const> all, std::span<std::size_t const> counts);
template <typename Solve>
stepped_solve_outcome solve_loops(c_loops loops, skeleton_solver_options options, Solve solve);
template <typename Floor>
std::optional<Floor> to_floor(skeleton_solver_optional_double floor);
template <typename Id>
std::int32_t value_or_absent(std::optional<Id> id);
std::size_t total_of(std::span<std::size_t const> counts);
std::size_t node_edge_id_count(graph const& held);
stepped_solve_outcome solve_plain(std::span<vector2 const> outline, solve_options const& options);
stepped_solve_outcome as_stepped(solve_outcome outcome);
vector2 to_library(skeleton_solver_vector2 point);
std::vector<vector2> to_library(std::span<skeleton_solver_vector2 const> points);
normalisation to_library(skeleton_solver_normalisation across);
winding_policy to_library(skeleton_solver_winding_policy policy);
diagnostic_kind to_library(skeleton_solver_diagnostic_kind kind);
skeleton_solver_vector2 to_c(vector2 point);
skeleton_solver_normalisation to_c(normalisation across);
skeleton_solver_diagnostic_kind to_c(diagnostic_kind kind);
skeleton_solver_causality_oracle to_c(causality_oracle oracle);
skeleton_solver_refusal_kind to_c(refusal_kind kind);
skeleton_solver_refusal_record to_c(input_refusal const& refusal);
skeleton_solver_diagnostic to_c(diagnostic const& each);
skeleton_solver_edge to_c(edge each);
skeleton_solver_interior_edge to_c(interior_edge each);
skeleton_solver_loop to_c(loop each);
skeleton_solver_index_kind index_kind_of(std::optional<std::variant<input_vertex_index, input_edge_index>> index);
skeleton_solver_element_kind element_kind_of(std::variant<edge_id, node_id> element);
std::int32_t id_value(edge_id id);
stepped_solve_result const& result_of(stepped_solve_outcome const& outcome);
}

namespace skeleton_solver::detail::c_interface
{
// A handle is the library object's own address, so each is read only as the type it has (Bevy package decision 11).
template <typename Target, typename Source>
Target& reinterpreted(Source& source)
{
    return reinterpret_cast<Target&>(source);
}

template <typename Value>
std::vector<std::span<Value const>> split_loops(std::span<Value const> all, std::span<std::size_t const> counts)
{
    std::vector<std::span<Value const>> loops;
    std::size_t start = 0;
    for (std::size_t const count : counts)
    {
        loops.push_back(all.subspan(start, count));
        start += count;
    }
    return loops;
}

template <typename Solve>
stepped_solve_outcome solve_loops(c_loops loops, skeleton_solver_options options, Solve solve)
{
    auto const vertices = to_library(loops.vertices);
    auto const vertex_loops = split_loops(std::span<vector2 const>{vertices}, loops.vertex_counts);
    auto const weight_loops = split_loops(loops.weights, loops.weight_counts);
    std::vector<hole> holes;
    for (std::size_t at = 1; at < vertex_loops.size(); ++at)
    {
        holes.push_back(hole{.vertices = vertex_loops[at], .weights = weight_loops[at]});
    }
    return solve(vertex_loops.front(),
                 solve_options{
                     .weights = weight_loops.front(),
                     .holes = holes,
                     .perceptual_floor = to_floor<perceptual_floor_length>(options.perceptual_floor),
                     .noise_floor = to_floor<noise_floor_length>(options.noise_floor),
                     .winding = to_library(options.winding),
                 });
}

template <typename Floor>
std::optional<Floor> to_floor(skeleton_solver_optional_double floor)
{
    return floor.has_value ? std::optional<Floor>{Floor{floor.value}} : std::nullopt;
}

template <typename Id>
std::int32_t value_or_absent(std::optional<Id> id)
{
    return id.has_value() ? id->value : skeleton_solver_absent;
}

std::size_t total_of(std::span<std::size_t const> counts)
{
    return std::accumulate(counts.begin(), counts.end(), std::size_t{0});
}

std::size_t node_edge_id_count(graph const& held)
{
    std::size_t count = 0;
    for (node const& each : held.nodes)
    {
        count += each.in_edges.value.size() + each.out_edges.value.size();
    }
    return count;
}

stepped_solve_outcome solve_plain(std::span<vector2 const> outline, solve_options const& options)
{
    return as_stepped(solve_skeleton(outline, options));
}

stepped_solve_outcome as_stepped(solve_outcome outcome)
{
    if (std::holds_alternative<input_refusal>(outcome))
    {
        return std::get<input_refusal>(std::move(outcome));
    }
    return stepped_solve_result{
        .snapshots = {},
        .result = std::move(std::get<solve_result>(outcome)),
        .first_failed_snapshot = std::nullopt,
    };
}

vector2 to_library(skeleton_solver_vector2 point)
{
    return {.x = point.x, .y = point.y};
}

std::vector<vector2> to_library(std::span<skeleton_solver_vector2 const> points)
{
    std::vector<vector2> converted(points.size());
    std::ranges::transform(points, converted.begin(), [](skeleton_solver_vector2 point) { return to_library(point); });
    return converted;
}

normalisation to_library(skeleton_solver_normalisation across)
{
    return {
        .centre = to_library(across.centre),
        .to_unit_scale = to_unit_factor{across.to_unit_scale},
        .from_unit_scale = from_unit_factor{across.from_unit_scale},
        .degenerate_extent = across.degenerate_extent,
    };
}

winding_policy to_library(skeleton_solver_winding_policy policy)
{
    switch (policy)
    {
    case skeleton_solver_winding_policy::normalise:
        return winding_policy::normalise;
    case skeleton_solver_winding_policy::as_given:
        return winding_policy::as_given;
    case skeleton_solver_winding_policy::count:
        break;
    }
    std::terminate();
}

diagnostic_kind to_library(skeleton_solver_diagnostic_kind kind)
{
    switch (kind)
    {
    case skeleton_solver_diagnostic_kind::winding_normalised:
        return diagnostic_kind::winding_normalised;
    case skeleton_solver_diagnostic_kind::vertices_canonicalised:
        return diagnostic_kind::vertices_canonicalised;
    case skeleton_solver_diagnostic_kind::step_failure:
        return diagnostic_kind::step_failure;
    case skeleton_solver_diagnostic_kind::unresolved_edges:
        return diagnostic_kind::unresolved_edges;
    case skeleton_solver_diagnostic_kind::coaxial_completion:
        return diagnostic_kind::coaxial_completion;
    case skeleton_solver_diagnostic_kind::causality_violation:
        return diagnostic_kind::causality_violation;
    case skeleton_solver_diagnostic_kind::simultaneous_across_rings:
        return diagnostic_kind::simultaneous_across_rings;
    case skeleton_solver_diagnostic_kind::multi_ring_step_refused:
        return diagnostic_kind::multi_ring_step_refused;
    case skeleton_solver_diagnostic_kind::holed_topology_violation:
        return diagnostic_kind::holed_topology_violation;
    case skeleton_solver_diagnostic_kind::holed_equal_time_violation:
        return diagnostic_kind::holed_equal_time_violation;
    case skeleton_solver_diagnostic_kind::holed_time_order_violation:
        return diagnostic_kind::holed_time_order_violation;
    case skeleton_solver_diagnostic_kind::holed_planarity_violation:
        return diagnostic_kind::holed_planarity_violation;
    case skeleton_solver_diagnostic_kind::holed_unculled_self_loop:
        return diagnostic_kind::holed_unculled_self_loop;
    case skeleton_solver_diagnostic_kind::count:
        break;
    }
    std::terminate();
}

skeleton_solver_vector2 to_c(vector2 point)
{
    return {.x = point.x, .y = point.y};
}

skeleton_solver_normalisation to_c(normalisation across)
{
    return {
        .centre = to_c(across.centre),
        .to_unit_scale = across.to_unit_scale.value,
        .from_unit_scale = across.from_unit_scale.value,
        .degenerate_extent = across.degenerate_extent,
    };
}

skeleton_solver_diagnostic_kind to_c(diagnostic_kind kind)
{
    switch (kind)
    {
    case diagnostic_kind::winding_normalised:
        return skeleton_solver_diagnostic_kind::winding_normalised;
    case diagnostic_kind::vertices_canonicalised:
        return skeleton_solver_diagnostic_kind::vertices_canonicalised;
    case diagnostic_kind::step_failure:
        return skeleton_solver_diagnostic_kind::step_failure;
    case diagnostic_kind::unresolved_edges:
        return skeleton_solver_diagnostic_kind::unresolved_edges;
    case diagnostic_kind::coaxial_completion:
        return skeleton_solver_diagnostic_kind::coaxial_completion;
    case diagnostic_kind::causality_violation:
        return skeleton_solver_diagnostic_kind::causality_violation;
    case diagnostic_kind::simultaneous_across_rings:
        return skeleton_solver_diagnostic_kind::simultaneous_across_rings;
    case diagnostic_kind::multi_ring_step_refused:
        return skeleton_solver_diagnostic_kind::multi_ring_step_refused;
    case diagnostic_kind::holed_topology_violation:
        return skeleton_solver_diagnostic_kind::holed_topology_violation;
    case diagnostic_kind::holed_equal_time_violation:
        return skeleton_solver_diagnostic_kind::holed_equal_time_violation;
    case diagnostic_kind::holed_time_order_violation:
        return skeleton_solver_diagnostic_kind::holed_time_order_violation;
    case diagnostic_kind::holed_planarity_violation:
        return skeleton_solver_diagnostic_kind::holed_planarity_violation;
    case diagnostic_kind::holed_unculled_self_loop:
        return skeleton_solver_diagnostic_kind::holed_unculled_self_loop;
    }
    std::terminate();
}

skeleton_solver_causality_oracle to_c(causality_oracle oracle)
{
    switch (oracle)
    {
    case causality_oracle::offset:
        return skeleton_solver_causality_oracle::offset;
    case causality_oracle::clearance:
        return skeleton_solver_causality_oracle::clearance;
    case causality_oracle::direction:
        return skeleton_solver_causality_oracle::direction;
    case causality_oracle::rate:
        return skeleton_solver_causality_oracle::rate;
    }
    std::terminate();
}

skeleton_solver_refusal_kind to_c(refusal_kind kind)
{
    switch (kind)
    {
    case refusal_kind::too_few_vertices:
        return skeleton_solver_refusal_kind::too_few_vertices;
    case refusal_kind::non_finite_vertex:
        return skeleton_solver_refusal_kind::non_finite_vertex;
    case refusal_kind::weight_count:
        return skeleton_solver_refusal_kind::weight_count;
    case refusal_kind::weight_not_finite_positive:
        return skeleton_solver_refusal_kind::weight_not_finite_positive;
    case refusal_kind::weight_ratio:
        return skeleton_solver_refusal_kind::weight_ratio;
    case refusal_kind::weight_change_without_corner:
        return skeleton_solver_refusal_kind::weight_change_without_corner;
    case refusal_kind::mis_wound_loop:
        return skeleton_solver_refusal_kind::mis_wound_loop;
    case refusal_kind::loop_conflict:
        return skeleton_solver_refusal_kind::loop_conflict;
    case refusal_kind::self_intersecting:
        return skeleton_solver_refusal_kind::self_intersecting;
    case refusal_kind::outline_touches_itself:
        return skeleton_solver_refusal_kind::outline_touches_itself;
    case refusal_kind::outline_without_area:
        return skeleton_solver_refusal_kind::outline_without_area;
    case refusal_kind::invalid_option:
        return skeleton_solver_refusal_kind::invalid_option;
    case refusal_kind::input_too_large:
        return skeleton_solver_refusal_kind::input_too_large;
    case refusal_kind::unsupported_floating_point_environment:
        return skeleton_solver_refusal_kind::unsupported_floating_point_environment;
    case refusal_kind::extent_out_of_range:
        return skeleton_solver_refusal_kind::extent_out_of_range;
    }
    std::terminate();
}

skeleton_solver_refusal_record to_c(input_refusal const& refusal)
{
    return {
        .kind = to_c(refusal.kind),
        .loop = value_or_absent(refusal.loop),
        .index_kind = index_kind_of(refusal.index),
        .index = refusal.index.has_value() ? std::visit([](auto index) { return index.value; }, *refusal.index)
                                           : skeleton_solver_absent,
        .detail_length = refusal.detail.size(),
    };
}

skeleton_solver_diagnostic to_c(diagnostic const& each)
{
    auto const causality = each.causality.value_or(causality_detail{});
    return {
        .kind = to_c(each.kind),
        .has_causality = each.causality.has_value(),
        .oracle = to_c(causality.oracle),
        .element_kind = element_kind_of(causality.element_id),
        .element_id = std::visit([](auto id) { return id.value; }, causality.element_id),
        .magnitude = causality.magnitude,
        .detail_length = each.detail.size(),
    };
}

skeleton_solver_edge to_c(edge each)
{
    return {.source = each.source.value, .target = value_or_absent(each.target), .basis = to_c(each.basis)};
}

skeleton_solver_interior_edge to_c(interior_edge each)
{
    return {
        .edge_id = each.edge_id.value,
        .clockwise_parent = each.clockwise_parent.value.value,
        .widdershins_parent = each.widdershins_parent.value.value,
        .length = each.length.value,
        .max_offset = {.has_value = each.max_offset.has_value(),
                       .value = each.max_offset.value_or(offset_time{}).value},
        .culled = each.culled,
    };
}

skeleton_solver_loop to_c(loop each)
{
    return {.start = each.start.value, .count = each.count};
}

skeleton_solver_index_kind index_kind_of(std::optional<std::variant<input_vertex_index, input_edge_index>> index)
{
    if (!index.has_value())
    {
        return skeleton_solver_index_kind::none;
    }
    return std::holds_alternative<input_vertex_index>(*index) ? skeleton_solver_index_kind::vertex
                                                              : skeleton_solver_index_kind::edge;
}

skeleton_solver_element_kind element_kind_of(std::variant<edge_id, node_id> element)
{
    return std::holds_alternative<node_id>(element) ? skeleton_solver_element_kind::node
                                                    : skeleton_solver_element_kind::edge;
}

std::int32_t id_value(edge_id id)
{
    return id.value;
}

stepped_solve_result const& result_of(stepped_solve_outcome const& outcome)
{
    return std::get<stepped_solve_result>(outcome);
}
}

using skeleton_solver::canonical_polygon;
using skeleton_solver::canonicalise_outcome;
using skeleton_solver::input_refusal;
using skeleton_solver::loop_map;
using skeleton_solver::stepped_solve_outcome;
using skeleton_solver::stepped_solve_result;
using skeleton_solver::detail::c_interface::c_loops;
using skeleton_solver::detail::c_interface::id_value;
using skeleton_solver::detail::c_interface::node_edge_id_count;
using skeleton_solver::detail::c_interface::reinterpreted;
using skeleton_solver::detail::c_interface::result_of;
using skeleton_solver::detail::c_interface::solve_loops;
using skeleton_solver::detail::c_interface::solve_plain;
using skeleton_solver::detail::c_interface::to_c;
using skeleton_solver::detail::c_interface::to_floor;
using skeleton_solver::detail::c_interface::to_library;
using skeleton_solver::detail::c_interface::total_of;
using skeleton_solver::detail::c_interface::value_or_absent;

extern "C"
{
    skeleton_solver_outcome* skeleton_solver_solve(skeleton_solver_vector2 const* vertices,
                                                   std::size_t const* loop_vertex_counts, double const* weights,
                                                   std::size_t const* loop_weight_counts, std::size_t loop_count,
                                                   skeleton_solver_options options) noexcept
    {
        auto const loops = c_loops{
            .vertices = {vertices, total_of({loop_vertex_counts, loop_count})},
            .vertex_counts = {loop_vertex_counts, loop_count},
            .weights = {weights, total_of({loop_weight_counts, loop_count})},
            .weight_counts = {loop_weight_counts, loop_count},
        };
        auto outcome = std::make_unique<stepped_solve_outcome>(solve_loops(loops, options, solve_plain));
        return &reinterpreted<skeleton_solver_outcome>(*outcome.release());
    }

    skeleton_solver_outcome* skeleton_solver_solve_stepped(skeleton_solver_vector2 const* vertices,
                                                           std::size_t const* loop_vertex_counts, double const* weights,
                                                           std::size_t const* loop_weight_counts,
                                                           std::size_t loop_count,
                                                           skeleton_solver_options options) noexcept
    {
        auto const loops = c_loops{
            .vertices = {vertices, total_of({loop_vertex_counts, loop_count})},
            .vertex_counts = {loop_vertex_counts, loop_count},
            .weights = {weights, total_of({loop_weight_counts, loop_count})},
            .weight_counts = {loop_weight_counts, loop_count},
        };
        auto outcome = std::make_unique<stepped_solve_outcome>(
            solve_loops(loops, options, skeleton_solver::solve_skeleton_stepped));
        return &reinterpreted<skeleton_solver_outcome>(*outcome.release());
    }

    skeleton_solver_canonical* skeleton_solver_canonicalise(skeleton_solver_vector2 const* vertices,
                                                            std::size_t vertex_count, double const* weights,
                                                            std::size_t weight_count,
                                                            skeleton_solver_optional_double perceptual_floor) noexcept
    {
        auto const points = to_library(std::span{vertices, vertex_count});
        auto outcome = skeleton_solver::canonicalise_for_solve(
            points, {weights, weight_count}, to_floor<skeleton_solver::perceptual_floor_length>(perceptual_floor));
        auto owned = std::make_unique<canonicalise_outcome>(std::move(outcome));
        return &reinterpreted<skeleton_solver_canonical>(*owned.release());
    }

    void skeleton_solver_outcome_free(skeleton_solver_outcome* outcome) noexcept
    {
        std::unique_ptr<stepped_solve_outcome> const owned{&reinterpreted<stepped_solve_outcome>(*outcome)};
    }

    void skeleton_solver_canonical_free(skeleton_solver_canonical* canonical) noexcept
    {
        std::unique_ptr<canonicalise_outcome> const owned{&reinterpreted<canonicalise_outcome>(*canonical)};
    }

    skeleton_solver_refusal const* skeleton_solver_outcome_refusal(skeleton_solver_outcome const* outcome) noexcept
    {
        auto const& held = reinterpreted<stepped_solve_outcome const>(*outcome);
        return std::holds_alternative<input_refusal>(held)
                   ? &reinterpreted<skeleton_solver_refusal const>(std::get<input_refusal>(held))
                   : nullptr;
    }

    skeleton_solver_refusal const*
    skeleton_solver_canonical_refusal(skeleton_solver_canonical const* canonical) noexcept
    {
        auto const& held = reinterpreted<canonicalise_outcome const>(*canonical);
        return std::holds_alternative<input_refusal>(held)
                   ? &reinterpreted<skeleton_solver_refusal const>(std::get<input_refusal>(held))
                   : nullptr;
    }

    skeleton_solver_graph const* skeleton_solver_outcome_graph(skeleton_solver_outcome const* outcome) noexcept
    {
        auto const& held = reinterpreted<stepped_solve_outcome const>(*outcome);
        return std::holds_alternative<stepped_solve_result>(held)
                   ? &reinterpreted<skeleton_solver_graph const>(result_of(held).result.graph)
                   : nullptr;
    }

    skeleton_solver_graph const* skeleton_solver_outcome_snapshot(skeleton_solver_outcome const* outcome,
                                                                  std::size_t index) noexcept
    {
        auto const& stepped = result_of(reinterpreted<stepped_solve_outcome const>(*outcome));
        return &reinterpreted<skeleton_solver_graph const>(stepped.snapshots.at(index));
    }

    skeleton_solver_refusal_record skeleton_solver_refusal_read(skeleton_solver_refusal const* refusal) noexcept
    {
        return to_c(reinterpreted<input_refusal const>(*refusal));
    }

    skeleton_solver_result_record skeleton_solver_outcome_read(skeleton_solver_outcome const* outcome) noexcept
    {
        auto const& stepped = result_of(reinterpreted<stepped_solve_outcome const>(*outcome));
        return {
            .complete = stepped.result.complete,
            .normalisation = to_c(stepped.result.normalisation),
            .diagnostic_count = stepped.result.diagnostics.size(),
            .loop_map_count = stepped.result.loop_maps.size(),
            .snapshot_count = stepped.snapshots.size(),
            .has_first_failed_snapshot = stepped.first_failed_snapshot.has_value(),
            .first_failed_snapshot = stepped.first_failed_snapshot.value_or(0),
        };
    }

    skeleton_solver_loop_map_record skeleton_solver_outcome_loop_map_read(skeleton_solver_outcome const* outcome,
                                                                          std::size_t index) noexcept
    {
        auto const& map = result_of(reinterpreted<stepped_solve_outcome const>(*outcome)).result.loop_maps.at(index);
        return {
            .vertex_count = map.vertex_to_node.size(),
            .edge_count = map.edge_to_edge.size(),
            .reversed = map.reversed,
        };
    }

    skeleton_solver_graph_record skeleton_solver_graph_read(skeleton_solver_graph const* graph) noexcept
    {
        auto const& held = reinterpreted<skeleton_solver::graph const>(*graph);
        return {
            .node_count = held.nodes.size(),
            .node_edge_id_count = node_edge_id_count(held),
            .edge_count = held.edges.size(),
            .interior_edge_count = held.interior_edges.size(),
            .exterior_weight_count = held.exterior_weights.size(),
            .loop_count = held.loops.size(),
            .num_exterior_nodes = held.num_exterior_nodes,
        };
    }

    skeleton_solver_canonical_record skeleton_solver_canonical_read(skeleton_solver_canonical const* canonical) noexcept
    {
        auto const& polygon = std::get<canonical_polygon>(reinterpreted<canonicalise_outcome const>(*canonical));
        return {
            .vertex_count = polygon.vertices.size(),
            .remap_count = polygon.index_remap.size(),
            .removed = polygon.removed.value,
            .max_deviation = polygon.max_deviation,
            .pinned = polygon.pinned.value,
            .pinned_under_floor = polygon.pinned_under_floor.value,
        };
    }

    skeleton_solver_version_record skeleton_solver_version() noexcept
    {
        return {
            .major = skeleton_solver::version_major,
            .minor = skeleton_solver::version_minor,
            .patch = skeleton_solver::version_patch,
            .string_length = skeleton_solver::version_string.size(),
        };
    }

    skeleton_solver_enum_counts skeleton_solver_enum_count() noexcept
    {
        return {
            .diagnostic_kinds = static_cast<std::int32_t>(skeleton_solver_diagnostic_kind::count),
            .causality_oracles = static_cast<std::int32_t>(skeleton_solver_causality_oracle::count),
            .refusal_kinds = static_cast<std::int32_t>(skeleton_solver_refusal_kind::count),
        };
    }

    void skeleton_solver_refusal_detail(skeleton_solver_refusal const* refusal, char* out) noexcept
    {
        std::ranges::copy(reinterpreted<input_refusal const>(*refusal).detail, out);
    }

    void skeleton_solver_outcome_diagnostics(skeleton_solver_outcome const* outcome,
                                             skeleton_solver_diagnostic* out) noexcept
    {
        auto const& diagnostics = result_of(reinterpreted<stepped_solve_outcome const>(*outcome)).result.diagnostics;
        std::ranges::transform(diagnostics, out, [](skeleton_solver::diagnostic const& each) { return to_c(each); });
    }

    void skeleton_solver_outcome_diagnostic_detail(skeleton_solver_outcome const* outcome, std::size_t index,
                                                   char* out) noexcept
    {
        auto const& diagnostics = result_of(reinterpreted<stepped_solve_outcome const>(*outcome)).result.diagnostics;
        std::ranges::copy(diagnostics.at(index).detail, out);
    }

    void skeleton_solver_outcome_loop_map_vertices(skeleton_solver_outcome const* outcome, std::size_t index,
                                                   std::int32_t* out) noexcept
    {
        loop_map const& map =
            result_of(reinterpreted<stepped_solve_outcome const>(*outcome)).result.loop_maps.at(index);
        std::ranges::transform(map.vertex_to_node, out,
                               [](std::optional<skeleton_solver::node_id> node) { return value_or_absent(node); });
    }

    void skeleton_solver_outcome_loop_map_edges(skeleton_solver_outcome const* outcome, std::size_t index,
                                                std::int32_t* out) noexcept
    {
        loop_map const& map =
            result_of(reinterpreted<stepped_solve_outcome const>(*outcome)).result.loop_maps.at(index);
        std::ranges::transform(map.edge_to_edge, out, id_value);
    }

    void skeleton_solver_graph_nodes(skeleton_solver_graph const* graph, skeleton_solver_node* out) noexcept
    {
        auto const& nodes = reinterpreted<skeleton_solver::graph const>(*graph).nodes;
        auto const written = std::span{out, nodes.size()};
        std::size_t first = 0;
        for (std::size_t at = 0; at < nodes.size(); ++at)
        {
            auto const in_count = nodes[at].in_edges.value.size();
            auto const out_count = nodes[at].out_edges.value.size();
            written[at] = {
                .position = to_c(nodes[at].position),
                .in_first = first,
                .in_count = in_count,
                .out_first = first + in_count,
                .out_count = out_count,
            };
            first += in_count + out_count;
        }
    }

    void skeleton_solver_graph_node_edge_ids(skeleton_solver_graph const* graph, std::int32_t* out) noexcept
    {
        auto const& held = reinterpreted<skeleton_solver::graph const>(*graph);
        auto next = std::span{out, node_edge_id_count(held)}.begin();
        for (auto const& node : held.nodes)
        {
            next = std::ranges::transform(node.in_edges.value, next, id_value).out;
            next = std::ranges::transform(node.out_edges.value, next, id_value).out;
        }
    }

    void skeleton_solver_graph_edges(skeleton_solver_graph const* graph, skeleton_solver_edge* out) noexcept
    {
        std::ranges::transform(reinterpreted<skeleton_solver::graph const>(*graph).edges, out,
                               [](skeleton_solver::edge const& each) { return to_c(each); });
    }

    void skeleton_solver_graph_interior_edges(skeleton_solver_graph const* graph,
                                              skeleton_solver_interior_edge* out) noexcept
    {
        std::ranges::transform(reinterpreted<skeleton_solver::graph const>(*graph).interior_edges, out,
                               [](skeleton_solver::interior_edge const& each) { return to_c(each); });
    }

    void skeleton_solver_graph_exterior_weights(skeleton_solver_graph const* graph, double* out) noexcept
    {
        std::ranges::copy(reinterpreted<skeleton_solver::graph const>(*graph).exterior_weights, out);
    }

    void skeleton_solver_graph_loops(skeleton_solver_graph const* graph, skeleton_solver_loop* out) noexcept
    {
        std::ranges::transform(reinterpreted<skeleton_solver::graph const>(*graph).loops, out,
                               [](skeleton_solver::loop each) { return to_c(each); });
    }

    void skeleton_solver_canonical_vertices(skeleton_solver_canonical const* canonical,
                                            skeleton_solver_vector2* out) noexcept
    {
        auto const& polygon = std::get<canonical_polygon>(reinterpreted<canonicalise_outcome const>(*canonical));
        std::ranges::transform(polygon.vertices, out, [](skeleton_solver::vector2 point) { return to_c(point); });
    }

    void skeleton_solver_canonical_remap(skeleton_solver_canonical const* canonical, std::int32_t* out) noexcept
    {
        auto const& polygon = std::get<canonical_polygon>(reinterpreted<canonicalise_outcome const>(*canonical));
        std::ranges::transform(
            polygon.index_remap, out,
            [](std::optional<skeleton_solver::canonical_vertex_index> index) { return value_or_absent(index); });
    }

    void skeleton_solver_version_string(char* out) noexcept
    {
        std::ranges::copy(skeleton_solver::version_string, out);
    }

    bool skeleton_solver_is_blocking(skeleton_solver_diagnostic_kind diagnostic_kind) noexcept
    {
        return skeleton_solver::is_blocking(to_library(diagnostic_kind));
    }

    skeleton_solver_vector2 skeleton_solver_normalise_position(skeleton_solver_normalisation across,
                                                               skeleton_solver_vector2 caller_position) noexcept
    {
        return to_c(skeleton_solver::normalise_position(to_library(across), to_library(caller_position)));
    }

    skeleton_solver_vector2 skeleton_solver_denormalise_position(skeleton_solver_normalisation across,
                                                                 skeleton_solver_vector2 unit_position) noexcept
    {
        return to_c(skeleton_solver::denormalise_position(to_library(across), to_library(unit_position)));
    }

    double skeleton_solver_normalise_length(skeleton_solver_normalisation across, double caller_length) noexcept
    {
        return skeleton_solver::normalise_length(to_library(across), caller_length);
    }

    double skeleton_solver_denormalise_length(skeleton_solver_normalisation across, double unit_length) noexcept
    {
        return skeleton_solver::denormalise_length(to_library(across), unit_length);
    }

    double skeleton_solver_normalise_area(skeleton_solver_normalisation across, double caller_area) noexcept
    {
        return skeleton_solver::normalise_area(to_library(across), caller_area);
    }

    double skeleton_solver_denormalise_area(skeleton_solver_normalisation across, double unit_area) noexcept
    {
        return skeleton_solver::denormalise_area(to_library(across), unit_area);
    }
}
