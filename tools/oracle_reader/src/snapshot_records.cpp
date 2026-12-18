#include "snapshot_records.h"

#include "block_ids.h"
#include "block_table.h"
#include "record_reader.h"
#include "record_values.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/read_fault.h>
#include <vector>

namespace skeleton_solver_oracle::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;

struct edge_start
{
    node_id source{};
    skeleton_solver::vector2 basis;
};

struct interior_sides
{
    skeleton_solver::clockwise_parent_id clockwise_parent{};
    skeleton_solver::widdershins_parent_id widdershins_parent{};
    skeleton_solver::length length{};
};

struct snapshot_tables
{
    block_table<skeleton_solver::vector2> positions{.kind = "node"};
    block_table<skeleton_solver::incoming_edge_ids> in_edges{.kind = "in"};
    block_table<skeleton_solver::outgoing_edge_ids> out_edges{.kind = "out"};
    block_table<edge_start> starts{.kind = "edge"};
    block_table<std::optional<node_id>> targets{.kind = "target"};
    block_table<interior_sides> sides{.kind = "interior"};
    block_table<std::optional<skeleton_solver::offset_time>> max_offsets{.kind = "max_offset"};
    block_table<bool> culled{.kind = "culled"};
};

[[nodiscard]] block_ids read_snapshot_ids(record_reader& reader, block_place place, exterior_count exterior);
void apply_snapshot(record_reader& reader, block_ids live, snapshot_tables& tables);
void check_references(record_reader& reader, block_ids live, snapshot_tables const& tables);
template <typename Adjacency>
void require_edges(record_reader& reader, block_table<Adjacency> const& table, id_range edges);
[[nodiscard]] skeleton_solver::graph compose_graph(snapshot_tables const& tables, graph_constants const& constants);
[[nodiscard]] edge_start read_edge_start(record_reader& reader);
[[nodiscard]] interior_sides read_sides(record_reader& reader);

std::vector<skeleton_solver::graph> read_snapshots(record_reader& reader, int count, graph_constants const& constants)
{
    snapshot_tables tables;
    std::vector<skeleton_solver::graph> snapshots;
    for (int place = 0; place < count && !reader.has_failed(); ++place)
    {
        block_ids const live =
            read_snapshot_ids(reader, block_place{place}, exterior_count{constants.num_exterior_nodes});
        if (reader.has_failed())
        {
            break;
        }
        apply_snapshot(reader, live, tables);
        check_references(reader, live, tables);
        if (reader.has_failed())
        {
            break;
        }
        snapshots.push_back(compose_graph(tables, constants));
    }
    return snapshots;
}

block_ids read_snapshot_ids(record_reader& reader, block_place place, exterior_count exterior)
{
    reader.take("snapshot", read_fault::inconsistent_count);
    expect_place(reader, place.value);
    node_range const nodes{make_ids_below(read_count(reader))};
    edge_range const edges{make_ids_below(read_count(reader))};
    bool const has_too_few_elements = exterior.value > nodes.value.end.value || exterior.value > edges.value.end.value;
    if (has_too_few_elements)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return make_block_ids(nodes, edges, exterior);
}

void apply_snapshot(record_reader& reader, block_ids live, snapshot_tables& tables)
{
    apply_block(reader, live.nodes.value, tables.positions, read_point);
    apply_block(reader, live.nodes.value, tables.in_edges,
                [](record_reader& from) { return skeleton_solver::incoming_edge_ids{read_list(from, read_edge_id)}; });
    apply_block(reader, live.nodes.value, tables.out_edges,
                [](record_reader& from) { return skeleton_solver::outgoing_edge_ids{read_list(from, read_edge_id)}; });
    apply_block(reader, live.edges.value, tables.starts, read_edge_start);
    apply_block(reader, live.edges.value, tables.targets, read_optional_node);
    apply_block(reader, live.interiors.value, tables.sides, read_sides);
    apply_block(reader, live.interiors.value, tables.max_offsets, read_offset);
    apply_block(reader, live.interiors.value, tables.culled, read_flag);
}

// The whole state is checked after every block, as a count that falls can leave a carried record pointing past it.
void check_references(record_reader& reader, block_ids live, snapshot_tables const& tables)
{
    require_edges(reader, tables.in_edges, live.edges.value);
    require_edges(reader, tables.out_edges, live.edges.value);
    for (auto const& entry : tables.starts.entries)
    {
        require_id(reader, entry.value.source.value, live.nodes.value, entry.line);
    }
    for (auto const& entry : tables.targets.entries)
    {
        if (entry.value)
        {
            require_id(reader, entry.value->value, live.nodes.value, entry.line);
        }
    }
    id_range const exterior_edges = make_ids_below(live.interiors.value.first.value);
    for (auto const& entry : tables.sides.entries)
    {
        require_id(reader, entry.value.clockwise_parent.value.value, exterior_edges, entry.line);
        require_id(reader, entry.value.widdershins_parent.value.value, exterior_edges, entry.line);
    }
}

template <typename Adjacency>
void require_edges(record_reader& reader, block_table<Adjacency> const& table, id_range edges)
{
    for (auto const& entry : table.entries)
    {
        for (auto const& id : entry.value.value)
        {
            require_id(reader, id.value, edges, entry.line);
        }
    }
}

skeleton_solver::graph compose_graph(snapshot_tables const& tables, graph_constants const& constants)
{
    skeleton_solver::graph graph{.nodes = {},
                                 .edges = {},
                                 .interior_edges = {},
                                 .exterior_weights = constants.exterior_weights,
                                 .loops = constants.loops,
                                 .num_exterior_nodes = constants.num_exterior_nodes};
    for (std::size_t id = 0; id < tables.positions.entries.size(); ++id)
    {
        graph.nodes.push_back(skeleton_solver::node{.position = tables.positions.entries[id].value,
                                                    .in_edges = tables.in_edges.entries[id].value,
                                                    .out_edges = tables.out_edges.entries[id].value});
    }
    for (std::size_t id = 0; id < tables.starts.entries.size(); ++id)
    {
        edge_start const& start = tables.starts.entries[id].value;
        graph.edges.push_back(skeleton_solver::edge{
            .source = start.source, .target = tables.targets.entries[id].value, .basis = start.basis});
    }
    for (std::size_t at = 0; at < tables.sides.entries.size(); ++at)
    {
        interior_sides const& sides = tables.sides.entries[at].value;
        graph.interior_edges.push_back(
            skeleton_solver::interior_edge{.edge_id = edge_id{constants.num_exterior_nodes + static_cast<int>(at)},
                                           .clockwise_parent = sides.clockwise_parent,
                                           .widdershins_parent = sides.widdershins_parent,
                                           .length = sides.length,
                                           .max_offset = tables.max_offsets.entries[at].value,
                                           .culled = tables.culled.entries[at].value});
    }
    return graph;
}

edge_start read_edge_start(record_reader& reader)
{
    return edge_start{.source = read_node_id(reader), .basis = read_point(reader)};
}

interior_sides read_sides(record_reader& reader)
{
    return interior_sides{.clockwise_parent = skeleton_solver::clockwise_parent_id{read_edge_id(reader)},
                          .widdershins_parent = skeleton_solver::widdershins_parent_id{read_edge_id(reader)},
                          .length = skeleton_solver::length{read_number(reader)}};
}
}
