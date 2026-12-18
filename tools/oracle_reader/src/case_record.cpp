#include "block_table.h"
#include "case_input_records.h"
#include "record_reader.h"
#include "record_values.h"
#include "result_records.h"
#include "snapshot_records.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
// The parts of a solved case's result, with the lines of those whose references the graph's counts bound.
struct solved_records
{
    std::vector<located<skeleton_solver::loop_map>> loop_maps;
    std::vector<located<skeleton_solver::diagnostic>> diagnostics;
    std::vector<skeleton_solver::graph> snapshots;
};

skeleton_solver::stepped_solve_result read_solved(record_reader& reader, case_input const& input);
graph_constants read_graph_constants(record_reader& reader);
void check_mapped_vertices(record_reader& reader, located<skeleton_solver::loop_map> const& map, id_range exterior);
void check_loop_maps(record_reader& reader, std::vector<located<skeleton_solver::loop_map>> const& maps,
                     int num_exterior_nodes);
void check_elements(record_reader& reader, std::vector<located<skeleton_solver::diagnostic>> const& diagnostics,
                    skeleton_solver::graph const& final_graph);
}

read_result<case_record> read_case(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_case 1"})};
    case_record record{.input = detail::read_case_input(reader), .outcome = {}};
    reader.take("outcome");
    std::string_view const word = reader.word();
    if (word == "refused")
    {
        record.outcome = detail::read_refusal(reader, record.input);
    }
    else if (word == "solved")
    {
        record.outcome = detail::read_solved(reader, record.input);
    }
    else
    {
        reader.fail(read_fault::invalid_value);
    }
    return detail::finish_read(reader, std::move(record));
}

namespace detail
{
skeleton_solver::stepped_solve_result read_solved(record_reader& reader, case_input const& input)
{
    skeleton_solver::stepped_solve_result stepped;
    reader.take("complete");
    stepped.result.complete = is_flag_set(reader);
    stepped.result.normalisation = read_normalisation(reader);
    solved_records records{
        .loop_maps = read_loop_maps(reader, input), .diagnostics = read_diagnostics(reader), .snapshots = {}};
    graph_constants const constants = read_graph_constants(reader);
    reader.take("snapshots");
    int const count = read_count(reader);
    if (count == 0)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    if (!is_absent(reader))
    {
        int const failed = read_count(reader);
        require_id(reader, failed, {.first = first_live_id{0}, .end = live_id_end{count}}, reader.line());
        stepped.first_failed_snapshot = static_cast<std::size_t>(failed);
    }
    records.snapshots = read_snapshots(reader, count, constants);
    if (reader.has_failed())
    {
        return stepped;
    }
    check_loop_maps(reader, records.loop_maps, constants.num_exterior_nodes);
    check_elements(reader, records.diagnostics, records.snapshots.back());
    for (auto& map : records.loop_maps)
    {
        stepped.result.loop_maps.push_back(std::move(map.value));
    }
    for (auto& diagnostic : records.diagnostics)
    {
        stepped.result.diagnostics.push_back(std::move(diagnostic.value));
    }
    stepped.result.graph = records.snapshots.back();
    stepped.snapshots = std::move(records.snapshots);
    return stepped;
}

graph_constants read_graph_constants(record_reader& reader)
{
    graph_constants constants;
    reader.take("exterior_nodes");
    constants.num_exterior_nodes = read_count(reader);
    reader.take("exterior_weights");
    constants.exterior_weights = read_number_list(reader);
    if (std::cmp_not_equal(constants.exterior_weights.size(), constants.num_exterior_nodes))
    {
        reader.fail(read_fault::inconsistent_count);
    }
    constants.loops = read_loop_table(reader, constants.num_exterior_nodes);
    return constants;
}

void check_loop_maps(record_reader& reader, std::vector<located<skeleton_solver::loop_map>> const& maps,
                     int num_exterior_nodes)
{
    id_range const exterior{.first = first_live_id{0}, .end = live_id_end{num_exterior_nodes}};
    for (auto const& map : maps)
    {
        check_mapped_vertices(reader, map, exterior);
        // `edge_to_edge` is the record after `vertex_to_node`.
        source_line const edges_line{map.line.value + 1};
        for (auto const edge : map.value.edge_to_edge)
        {
            require_id(reader, edge.value, exterior, edges_line);
        }
    }
}

void check_mapped_vertices(record_reader& reader, located<skeleton_solver::loop_map> const& map, id_range exterior)
{
    for (auto const& node : map.value.vertex_to_node)
    {
        if (node)
        {
            require_id(reader, node->value, exterior, map.line);
        }
    }
}

// A clearance violation names a node, and the other oracles an interior edge.
void check_elements(record_reader& reader, std::vector<located<skeleton_solver::diagnostic>> const& diagnostics,
                    skeleton_solver::graph const& final_graph)
{
    id_range const nodes{.first = first_live_id{0}, .end = live_id_end{static_cast<int>(final_graph.nodes.size())}};
    id_range const interiors{.first = first_live_id{final_graph.num_exterior_nodes},
                             .end = live_id_end{static_cast<int>(final_graph.edges.size())}};
    for (auto const& diagnostic : diagnostics)
    {
        if (!diagnostic.value.causality)
        {
            continue;
        }
        auto const& element = diagnostic.value.causality->element_id;
        int const id = std::visit([](auto const& named) { return named.value; }, element);
        bool const is_node = std::holds_alternative<skeleton_solver::node_id>(element);
        require_id(reader, id, is_node ? nodes : interiors, diagnostic.line);
    }
}
}
}
