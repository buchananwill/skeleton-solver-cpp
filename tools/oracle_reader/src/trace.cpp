#include "block_ids.h"
#include "block_table.h"
#include "located.h"
#include "record_reader.h"
#include "record_runs.h"
#include "record_values.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/strong_value.h>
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
using accepted_range = skeleton_solver::strong_value<struct accepted_range_tag, id_range>;

struct boundary_tables
{
    block_table<skeleton_solver::vector2> positions{.kind = "position"};
    block_table<std::optional<skeleton_solver::offset_time>> max_offsets{.kind = "max_offset"};
    block_table<bool> accepted{.kind = "accepted"};
    block_table<wavefront_link> links{.kind = "link"};
};

struct boundary_ids
{
    block_ids elements;
    accepted_range accepted;
};

[[nodiscard]] std::vector<boundary> read_boundaries(record_reader& reader, int count, exterior_count exterior);
[[nodiscard]] boundary_ids read_boundary_ids(record_reader& reader, block_place place, exterior_count exterior);
[[nodiscard]] std::vector<std::vector<skeleton_solver::edge_id>> read_step_inputs(record_reader& reader,
                                                                                  id_range interiors);
[[nodiscard]] std::vector<skeleton_solver::edge_id> read_step_input(record_reader& reader, id_range interiors);
void apply_boundary(record_reader& reader, boundary_ids live, boundary_tables& tables);
void check_links(record_reader& reader, id_range edges, block_table<wavefront_link> const& links);
[[nodiscard]] boundary compose_boundary(boundary_tables const& tables,
                                        std::vector<std::vector<skeleton_solver::edge_id>> inputs);
[[nodiscard]] wavefront_link read_link(record_reader& reader);
template <typename Neighbour>
[[nodiscard]] std::optional<Neighbour> read_neighbour(record_reader& reader);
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
    reader.take("exterior");
    detail::exterior_count const exterior{detail::read_count(reader)};
    std::vector<boundary> boundaries = detail::read_boundaries(reader, count, exterior);
    return detail::finish_read(reader,
                               trace{.num_exterior_edges = exterior.value, .boundaries = std::move(boundaries)});
}

namespace detail
{
std::vector<boundary> read_boundaries(record_reader& reader, int count, exterior_count exterior)
{
    boundary_tables tables;
    std::vector<boundary> boundaries;
    for (int place = 0; place < count && !reader.has_failed(); ++place)
    {
        boundary_ids const live = read_boundary_ids(reader, block_place{place}, exterior);
        if (reader.has_failed())
        {
            break;
        }
        std::vector<std::vector<skeleton_solver::edge_id>> inputs =
            read_step_inputs(reader, live.elements.interiors.value);
        apply_boundary(reader, live, tables);
        check_links(reader, live.elements.edges.value, tables.links);
        if (reader.has_failed())
        {
            break;
        }
        boundaries.push_back(compose_boundary(tables, std::move(inputs)));
    }
    return boundaries;
}

boundary_ids read_boundary_ids(record_reader& reader, block_place place, exterior_count exterior)
{
    reader.take("boundary", read_fault::inconsistent_count);
    expect_place(reader, place.value);
    node_range const nodes{make_ids_below(read_count(reader))};
    edge_range const edges{make_ids_below(read_count(reader))};
    accepted_range const accepted{make_ids_below(read_count(reader))};
    if (exterior.value > edges.value.end.value)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return boundary_ids{.elements = make_block_ids(nodes, edges, exterior), .accepted = accepted};
}

std::vector<std::vector<skeleton_solver::edge_id>> read_step_inputs(record_reader& reader, id_range interiors)
{
    return read_counted_run(reader, counted_kind{"inputs"}, run_kind{"input"},
                            [interiors](record_reader& from) { return read_step_input(from, interiors); });
}

std::vector<skeleton_solver::edge_id> read_step_input(record_reader& reader, id_range interiors)
{
    std::vector<skeleton_solver::edge_id> edges = read_list(reader, read_edge_id);
    for (auto const& edge : edges)
    {
        require_id(reader, edge.value, interiors, reader.get_line());
    }
    return edges;
}

void apply_boundary(record_reader& reader, boundary_ids live, boundary_tables& tables)
{
    apply_block(reader, live.elements.nodes.value, tables.positions, read_point);
    apply_block(reader, live.elements.interiors.value, tables.max_offsets, read_offset);
    apply_block(reader, live.accepted.value, tables.accepted, read_flag);
    apply_block(reader, live.elements.interiors.value, tables.links, read_link);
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

boundary compose_boundary(boundary_tables const& tables, std::vector<std::vector<skeleton_solver::edge_id>> inputs)
{
    return boundary{.inputs = std::move(inputs),
                    .positions = copy_values(tables.positions.entries),
                    .max_offsets = copy_values(tables.max_offsets.entries),
                    .accepted = copy_values(tables.accepted.entries),
                    .links = copy_values(tables.links.entries)};
}

wavefront_link read_link(record_reader& reader)
{
    return wavefront_link{.clockwise = read_neighbour<clockwise_neighbour>(reader),
                          .widdershins = read_neighbour<widdershins_neighbour>(reader)};
}

template <typename Neighbour>
std::optional<Neighbour> read_neighbour(record_reader& reader)
{
    return read_optional(reader, [](record_reader& from) { return Neighbour{read_edge_id(from)}; });
}
}
}
