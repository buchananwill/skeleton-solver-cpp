#include "block_table.h"
#include "record_reader.h"
#include "record_values.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <skeleton_solver_oracle/trace.h>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
struct boundary_tables
{
    block_table<skeleton_solver::vector2> positions{.kind = "position"};
    block_table<std::optional<skeleton_solver::offset_time>> max_offsets{.kind = "max_offset"};
    block_table<bool> accepted{.kind = "accepted"};
    block_table<wavefront_link> links{.kind = "link"};
};

struct boundary_ids
{
    id_range nodes;
    id_range edges;
    id_range interiors;
    id_range accepted;
};

boundary_ids read_boundary_header(record_reader& reader, int place, int num_exterior_edges);
std::vector<std::vector<skeleton_solver::edge_id>> read_step_inputs(record_reader& reader, id_range interiors);
void apply_boundary(record_reader& reader, boundary_ids const& live, boundary_tables& tables);
void check_links(record_reader& reader, id_range edges, block_table<wavefront_link> const& links);
std::optional<skeleton_solver::offset_time> read_bound(record_reader& reader);
wavefront_link read_link(record_reader& reader);
}

read_result<trace> read_trace(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_trace 1"})};
    reader.take("boundaries");
    int const count = detail::read_count(reader);
    if (count == 0)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    trace read{.num_exterior_edges = 0, .boundaries = {}};
    reader.take("exterior");
    read.num_exterior_edges = detail::read_count(reader);
    detail::boundary_tables tables;
    for (int place = 0; place < count && !reader.has_failed(); ++place)
    {
        detail::boundary_ids const live = detail::read_boundary_header(reader, place, read.num_exterior_edges);
        if (reader.has_failed())
        {
            break;
        }
        boundary next;
        next.inputs = detail::read_step_inputs(reader, live.interiors);
        detail::apply_boundary(reader, live, tables);
        detail::check_links(reader, live.edges, tables.links);
        next.positions = detail::values_of(tables.positions);
        next.max_offsets = detail::values_of(tables.max_offsets);
        next.accepted = detail::values_of(tables.accepted);
        next.links = detail::values_of(tables.links);
        read.boundaries.push_back(std::move(next));
    }
    return detail::finish_read(reader, std::move(read));
}

namespace detail
{
boundary_ids read_boundary_header(record_reader& reader, int place, int num_exterior_edges)
{
    reader.take("boundary", read_fault::inconsistent_count);
    expect_place(reader, place);
    int const node_count = read_count(reader);
    int const edge_count = read_count(reader);
    int const accepted_count = read_count(reader);
    if (num_exterior_edges > edge_count)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return boundary_ids{.nodes = {.first = first_live_id{0}, .end = live_id_end{node_count}},
                        .edges = {.first = first_live_id{0}, .end = live_id_end{edge_count}},
                        .interiors = {.first = first_live_id{num_exterior_edges}, .end = live_id_end{edge_count}},
                        .accepted = {.first = first_live_id{0}, .end = live_id_end{accepted_count}}};
}

std::vector<std::vector<skeleton_solver::edge_id>> read_step_inputs(record_reader& reader, id_range interiors)
{
    reader.take("inputs");
    int const count = read_count(reader);
    std::vector<std::vector<skeleton_solver::edge_id>> inputs;
    for (int place = 0; place < count && !reader.has_failed(); ++place)
    {
        reader.take("input", read_fault::inconsistent_count);
        expect_place(reader, place);
        std::vector<skeleton_solver::edge_id> edges;
        for (int const id : read_id_list(reader))
        {
            require_id(reader, id, interiors, reader.line());
            edges.push_back(skeleton_solver::edge_id{id});
        }
        inputs.push_back(std::move(edges));
    }
    return inputs;
}

void apply_boundary(record_reader& reader, boundary_ids const& live, boundary_tables& tables)
{
    apply_block(reader, live.nodes, tables.positions, read_point);
    apply_block(reader, live.interiors, tables.max_offsets, read_bound);
    apply_block(reader, live.accepted, tables.accepted, is_flag_set);
    apply_block(reader, live.interiors, tables.links, read_link);
}

void check_links(record_reader& reader, id_range edges, block_table<wavefront_link> const& links)
{
    for (auto const& entry : links.entries)
    {
        if (entry.value.clockwise)
        {
            require_id(reader, entry.value.clockwise->value.value, edges, entry.line);
        }
        if (entry.value.widdershins)
        {
            require_id(reader, entry.value.widdershins->value.value, edges, entry.line);
        }
    }
}

std::optional<skeleton_solver::offset_time> read_bound(record_reader& reader)
{
    if (is_absent(reader))
    {
        return std::nullopt;
    }
    return skeleton_solver::offset_time{read_number(reader)};
}

wavefront_link read_link(record_reader& reader)
{
    wavefront_link link;
    if (!is_absent(reader))
    {
        link.clockwise = clockwise_neighbour{skeleton_solver::edge_id{read_count(reader)}};
    }
    if (!is_absent(reader))
    {
        link.widdershins = widdershins_neighbour{skeleton_solver::edge_id{read_count(reader)}};
    }
    return link;
}
}
}
