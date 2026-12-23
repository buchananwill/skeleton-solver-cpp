#include "solve_outcome_bits.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using bit_entries = std::vector<std::string>;

void add_entry(bit_entries& entries, std::string_view name, std::int64_t value);
void add_number(bit_entries& entries, std::string_view name, double value);
void add_point(bit_entries& entries, std::string_view name, skeleton_solver::vector2 value);
void add_graph(bit_entries& entries, skeleton_solver::graph const& listed);
void add_node(bit_entries& entries, skeleton_solver::node const& listed);
void add_edge(bit_entries& entries, skeleton_solver::edge const& listed);
void add_interior_edge(bit_entries& entries, skeleton_solver::interior_edge const& listed);
void add_loop_map(bit_entries& entries, skeleton_solver::loop_map const& listed);
void add_diagnostic(bit_entries& entries, skeleton_solver::diagnostic const& listed);
void add_solve_result(bit_entries& entries, skeleton_solver::solve_result const& listed);
void add_refusal(bit_entries& entries, skeleton_solver::input_refusal const& listed);
}

std::vector<std::string> list_outcome_bits(skeleton_solver::stepped_solve_outcome const& outcome)
{
    detail::bit_entries entries;
    detail::add_entry(entries, "alternative", static_cast<std::int64_t>(outcome.index()));
    if (std::holds_alternative<skeleton_solver::input_refusal>(outcome))
    {
        detail::add_refusal(entries, std::get<skeleton_solver::input_refusal>(outcome));
        return entries;
    }
    auto const& stepped = std::get<skeleton_solver::stepped_solve_result>(outcome);
    detail::add_entry(entries, "snapshots", static_cast<std::int64_t>(stepped.snapshots.size()));
    for (skeleton_solver::graph const& snapshot : stepped.snapshots)
    {
        detail::add_graph(entries, snapshot);
    }
    detail::add_entry(entries, "has first failed snapshot", stepped.first_failed_snapshot.has_value() ? 1 : 0);
    detail::add_entry(entries, "first failed snapshot",
                      static_cast<std::int64_t>(stepped.first_failed_snapshot.value_or(std::size_t{0})));
    detail::add_solve_result(entries, stepped.result);
    return entries;
}

namespace detail
{
void add_entry(bit_entries& entries, std::string_view name, std::int64_t value)
{
    entries.push_back(std::string{name} + " " + std::to_string(value));
}

void add_number(bit_entries& entries, std::string_view name, double value)
{
    entries.push_back(std::string{name} + " bits " + std::to_string(std::bit_cast<std::uint64_t>(value)));
}

void add_point(bit_entries& entries, std::string_view name, skeleton_solver::vector2 value)
{
    add_number(entries, std::string{name} + " x", value.x);
    add_number(entries, std::string{name} + " y", value.y);
}

void add_graph(bit_entries& entries, skeleton_solver::graph const& listed)
{
    add_entry(entries, "exterior nodes", listed.num_exterior_nodes);
    add_entry(entries, "nodes", static_cast<std::int64_t>(listed.nodes.size()));
    for (skeleton_solver::node const& each : listed.nodes)
    {
        add_node(entries, each);
    }
    add_entry(entries, "edges", static_cast<std::int64_t>(listed.edges.size()));
    for (skeleton_solver::edge const& each : listed.edges)
    {
        add_edge(entries, each);
    }
    add_entry(entries, "interior edges", static_cast<std::int64_t>(listed.interior_edges.size()));
    for (skeleton_solver::interior_edge const& each : listed.interior_edges)
    {
        add_interior_edge(entries, each);
    }
    add_entry(entries, "exterior weights", static_cast<std::int64_t>(listed.exterior_weights.size()));
    for (double const weight : listed.exterior_weights)
    {
        add_number(entries, "weight", weight);
    }
    add_entry(entries, "loops", static_cast<std::int64_t>(listed.loops.size()));
    for (skeleton_solver::loop const& each : listed.loops)
    {
        add_entry(entries, "loop start", each.start.value);
        add_entry(entries, "loop count", each.count);
    }
}

void add_node(bit_entries& entries, skeleton_solver::node const& listed)
{
    add_point(entries, "node", listed.position);
    add_entry(entries, "in edges", static_cast<std::int64_t>(listed.in_edges.value.size()));
    for (skeleton_solver::edge_id const id : listed.in_edges.value)
    {
        add_entry(entries, "in edge", id.value);
    }
    add_entry(entries, "out edges", static_cast<std::int64_t>(listed.out_edges.value.size()));
    for (skeleton_solver::edge_id const id : listed.out_edges.value)
    {
        add_entry(entries, "out edge", id.value);
    }
}

void add_edge(bit_entries& entries, skeleton_solver::edge const& listed)
{
    add_entry(entries, "source", listed.source.value);
    add_entry(entries, "has target", listed.target.has_value() ? 1 : 0);
    add_entry(entries, "target", listed.target ? listed.target->value : 0);
    add_point(entries, "basis", listed.basis);
}

void add_interior_edge(bit_entries& entries, skeleton_solver::interior_edge const& listed)
{
    add_entry(entries, "edge id", listed.edge_id.value);
    add_entry(entries, "clockwise parent", listed.clockwise_parent.value.value);
    add_entry(entries, "widdershins parent", listed.widdershins_parent.value.value);
    add_number(entries, "length", listed.length.value);
    add_entry(entries, "has max offset", listed.max_offset.has_value() ? 1 : 0);
    add_number(entries, "max offset", listed.max_offset ? listed.max_offset->value : 0);
    add_entry(entries, "culled", listed.culled ? 1 : 0);
}

void add_loop_map(bit_entries& entries, skeleton_solver::loop_map const& listed)
{
    add_entry(entries, "vertex_to_node", static_cast<std::int64_t>(listed.vertex_to_node.size()));
    for (std::optional<skeleton_solver::node_id> const id : listed.vertex_to_node)
    {
        add_entry(entries, "has node", id.has_value() ? 1 : 0);
        add_entry(entries, "node", id ? id->value : 0);
    }
    add_entry(entries, "edge_to_edge", static_cast<std::int64_t>(listed.edge_to_edge.size()));
    for (skeleton_solver::edge_id const id : listed.edge_to_edge)
    {
        add_entry(entries, "edge", id.value);
    }
    add_entry(entries, "reversed", listed.reversed ? 1 : 0);
}

void add_diagnostic(bit_entries& entries, skeleton_solver::diagnostic const& listed)
{
    add_entry(entries, "diagnostic kind", static_cast<std::int64_t>(listed.kind));
    add_entry(entries, "has causality", listed.causality.has_value() ? 1 : 0);
    if (!listed.causality)
    {
        return;
    }
    add_entry(entries, "oracle", static_cast<std::int64_t>(listed.causality->oracle));
    add_entry(entries, "element kind", static_cast<std::int64_t>(listed.causality->element_id.index()));
    add_entry(entries, "element",
              std::visit([](auto id) { return static_cast<std::int64_t>(id.value); }, listed.causality->element_id));
    add_number(entries, "magnitude", listed.causality->magnitude);
}

void add_solve_result(bit_entries& entries, skeleton_solver::solve_result const& listed)
{
    add_graph(entries, listed.graph);
    add_entry(entries, "diagnostics", static_cast<std::int64_t>(listed.diagnostics.size()));
    for (skeleton_solver::diagnostic const& each : listed.diagnostics)
    {
        add_diagnostic(entries, each);
    }
    add_entry(entries, "loop maps", static_cast<std::int64_t>(listed.loop_maps.size()));
    for (skeleton_solver::loop_map const& each : listed.loop_maps)
    {
        add_loop_map(entries, each);
    }
    add_point(entries, "centre", listed.normalisation.centre);
    add_number(entries, "to_unit_scale", listed.normalisation.to_unit_scale.value);
    add_number(entries, "from_unit_scale", listed.normalisation.from_unit_scale.value);
    add_entry(entries, "degenerate_extent", listed.normalisation.degenerate_extent ? 1 : 0);
    add_entry(entries, "complete", listed.complete ? 1 : 0);
}

void add_refusal(bit_entries& entries, skeleton_solver::input_refusal const& listed)
{
    add_entry(entries, "refusal kind", static_cast<std::int64_t>(listed.kind));
    add_entry(entries, "has loop", listed.loop.has_value() ? 1 : 0);
    add_entry(entries, "loop", listed.loop ? listed.loop->value : 0);
    add_entry(entries, "has index", listed.index.has_value() ? 1 : 0);
    if (!listed.index)
    {
        return;
    }
    add_entry(entries, "index kind", static_cast<std::int64_t>(listed.index->index()));
    add_entry(entries, "index", std::visit([](auto id) { return static_cast<std::int64_t>(id.value); }, *listed.index));
}
}
}
