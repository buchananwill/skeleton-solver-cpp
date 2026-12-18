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
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/strong_value.h>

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
using snapshot_count = skeleton_solver::strong_value<struct snapshot_count_tag, int>;

// What the `snapshots` record states ahead of its blocks.
struct snapshot_header
{
    snapshot_count count{};
    std::optional<std::size_t> first_failed;
};

skeleton_solver::stepped_solve_outcome read_outcome(record_reader& reader, case_input const& input);
skeleton_solver::stepped_solve_result read_solved(record_reader& reader, case_input const& input);
graph_constants read_graph_constants(record_reader& reader);
snapshot_header read_snapshot_count(record_reader& reader);
void check_mapped_vertices(record_reader& reader, located<skeleton_solver::loop_map> const& map, id_range exterior);
void check_loop_maps(record_reader& reader, std::vector<located<skeleton_solver::loop_map>> const& maps,
                     int num_exterior_nodes);
void check_elements(record_reader& reader, std::vector<located<skeleton_solver::diagnostic>> const& diagnostics,
                    skeleton_solver::graph const& final_graph);
}

read_result<case_record> read_case(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_case 1"})};
    case_input input = detail::read_case_input(reader);
    skeleton_solver::stepped_solve_outcome outcome = detail::read_outcome(reader, input);
    return detail::finish_read(reader, case_record{.input = std::move(input), .outcome = std::move(outcome)});
}

namespace detail
{
skeleton_solver::stepped_solve_outcome read_outcome(record_reader& reader, case_input const& input)
{
    reader.take("outcome");
    std::string_view const word = reader.word();
    if (word == "refused")
    {
        return read_refusal(reader, input);
    }
    if (word != "solved")
    {
        reader.fail(read_fault::invalid_value);
    }
    return read_solved(reader, input);
}

skeleton_solver::stepped_solve_result read_solved(record_reader& reader, case_input const& input)
{
    reader.take("complete");
    bool const is_complete = is_flag_set(reader);
    skeleton_solver::normalisation const normalisation = read_normalisation(reader);
    auto loop_maps = read_loop_maps(reader, input);
    auto diagnostics = read_diagnostics(reader);
    graph_constants const constants = read_graph_constants(reader);
    snapshot_header const header = read_snapshot_count(reader);
    std::vector<skeleton_solver::graph> snapshots = read_snapshots(reader, header.count.value, constants);
    if (reader.has_failed())
    {
        return {};
    }
    check_loop_maps(reader, loop_maps, constants.num_exterior_nodes);
    check_elements(reader, diagnostics, snapshots.back());
    skeleton_solver::graph graph = snapshots.back();
    return skeleton_solver::stepped_solve_result{.snapshots = std::move(snapshots),
                                                 .result = {.graph = std::move(graph),
                                                            .diagnostics = values_of(std::move(diagnostics)),
                                                            .loop_maps = values_of(std::move(loop_maps)),
                                                            .normalisation = normalisation,
                                                            .complete = is_complete},
                                                 .first_failed_snapshot = header.first_failed};
}

graph_constants read_graph_constants(record_reader& reader)
{
    reader.take("exterior_nodes");
    int const num_exterior_nodes = read_count(reader);
    reader.take("exterior_weights");
    std::vector<double> weights = read_number_list(reader);
    if (std::cmp_not_equal(weights.size(), num_exterior_nodes))
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return graph_constants{.exterior_weights = std::move(weights),
                           .loops = read_loop_table(reader, num_exterior_nodes),
                           .num_exterior_nodes = num_exterior_nodes};
}

snapshot_header read_snapshot_count(record_reader& reader)
{
    reader.take("snapshots");
    int const count = read_count(reader);
    if (count == 0)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    if (is_absent(reader))
    {
        return snapshot_header{.count = snapshot_count{count}, .first_failed = std::nullopt};
    }
    int const failed = read_count(reader);
    require_id(reader, failed, {.first = first_live_id{0}, .end = live_id_end{count}}, reader.line());
    return snapshot_header{.count = snapshot_count{count}, .first_failed = static_cast<std::size_t>(failed)};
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
