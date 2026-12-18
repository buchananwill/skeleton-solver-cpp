#include "snapshot_records.h"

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

struct block_ids
{
    node_range nodes;
    edge_range edges;
    interior_range interiors;
};

block_ids read_snapshot_header(record_reader& reader, int place, int num_exterior_nodes);
void apply_snapshot(record_reader& reader, block_ids const& live, snapshot_tables& tables);
void check_references(record_reader& reader, block_ids const& live, snapshot_tables const& tables);
skeleton_solver::graph compose_graph(snapshot_tables const& tables, graph_constants const& constants);
std::vector<edge_id> read_edge_ids(record_reader& reader);
edge_start read_edge_start(record_reader& reader);
std::optional<node_id> read_target(record_reader& reader);
interior_sides read_sides(record_reader& reader);
std::optional<skeleton_solver::offset_time> read_offset(record_reader& reader);

std::vector<skeleton_solver::graph> read_snapshots(record_reader& reader, int count, graph_constants const& constants)
{
    snapshot_tables tables;
    std::vector<skeleton_solver::graph> snapshots;
    for (int place = 0; place < count && !reader.has_failed(); ++place)
    {
        block_ids const live = read_snapshot_header(reader, place, constants.num_exterior_nodes);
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

block_ids read_snapshot_header(record_reader& reader, int place, int num_exterior_nodes)
{
    reader.take("snapshot", read_fault::inconsistent_count);
    expect_place(reader, place);
    int const node_count = read_count(reader);
    int const edge_count = read_count(reader);
    if (num_exterior_nodes > node_count || num_exterior_nodes > edge_count)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return block_ids{.nodes = node_range{{.first = first_live_id{0}, .end = live_id_end{node_count}}},
                     .edges = edge_range{{.first = first_live_id{0}, .end = live_id_end{edge_count}}},
                     .interiors =
                         interior_range{{.first = first_live_id{num_exterior_nodes}, .end = live_id_end{edge_count}}}};
}

void apply_snapshot(record_reader& reader, block_ids const& live, snapshot_tables& tables)
{
    apply_block(reader, live.nodes.value, tables.positions, read_point);
    apply_block(reader, live.nodes.value, tables.in_edges,
                [](record_reader& from) { return skeleton_solver::incoming_edge_ids{read_edge_ids(from)}; });
    apply_block(reader, live.nodes.value, tables.out_edges,
                [](record_reader& from) { return skeleton_solver::outgoing_edge_ids{read_edge_ids(from)}; });
    apply_block(reader, live.edges.value, tables.starts, read_edge_start);
    apply_block(reader, live.edges.value, tables.targets, read_target);
    apply_block(reader, live.interiors.value, tables.sides, read_sides);
    apply_block(reader, live.interiors.value, tables.max_offsets, read_offset);
    apply_block(reader, live.interiors.value, tables.culled, is_flag_set);
}

// The whole state is checked after every block, as a count that falls can leave a carried record pointing past it.
void check_references(record_reader& reader, block_ids const& live, snapshot_tables const& tables)
{
    for (auto const& entry : tables.in_edges.entries)
    {
        for (edge_id const id : entry.value.value)
        {
            require_id(reader, id.value, live.edges.value, entry.line);
        }
    }
    for (auto const& entry : tables.out_edges.entries)
    {
        for (edge_id const id : entry.value.value)
        {
            require_id(reader, id.value, live.edges.value, entry.line);
        }
    }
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
    id_range const exterior_edges{.first = first_live_id{0}, .end = live_id_end{live.interiors.value.first.value}};
    for (auto const& entry : tables.sides.entries)
    {
        require_id(reader, entry.value.clockwise_parent.value.value, exterior_edges, entry.line);
        require_id(reader, entry.value.widdershins_parent.value.value, exterior_edges, entry.line);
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

std::vector<edge_id> read_edge_ids(record_reader& reader)
{
    std::vector<edge_id> ids;
    for (int const id : read_id_list(reader))
    {
        ids.push_back(edge_id{id});
    }
    return ids;
}

edge_start read_edge_start(record_reader& reader)
{
    node_id const source{read_count(reader)};
    return edge_start{.source = source, .basis = read_point(reader)};
}

std::optional<node_id> read_target(record_reader& reader)
{
    if (is_absent(reader))
    {
        return std::nullopt;
    }
    return node_id{read_count(reader)};
}

interior_sides read_sides(record_reader& reader)
{
    skeleton_solver::clockwise_parent_id const clockwise{edge_id{read_count(reader)}};
    skeleton_solver::widdershins_parent_id const widdershins{edge_id{read_count(reader)}};
    return interior_sides{.clockwise_parent = clockwise,
                          .widdershins_parent = widdershins,
                          .length = skeleton_solver::length{read_number(reader)}};
}

std::optional<skeleton_solver::offset_time> read_offset(record_reader& reader)
{
    if (is_absent(reader))
    {
        return std::nullopt;
    }
    return skeleton_solver::offset_time{read_number(reader)};
}
}
