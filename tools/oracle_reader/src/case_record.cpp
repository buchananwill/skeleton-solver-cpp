#include "block_ids.h"
#include "block_table.h"
#include "case_input_records.h"
#include "located.h"
#include "record_reader.h"
#include "record_values.h"
#include "result_records.h"
#include "snapshot_records.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/graph.h>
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
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
using snapshot_count = skeleton_solver::strong_value<struct snapshot_count_tag, int>;

struct snapshot_header
{
    snapshot_count count{};
    std::optional<std::size_t> first_failed;
};

[[nodiscard]] skeleton_solver::stepped_solve_outcome read_outcome(record_reader& reader, case_input const& input);
[[nodiscard]] skeleton_solver::stepped_solve_result read_solved(record_reader& reader, case_input const& input);
[[nodiscard]] graph_constants read_graph_constants(record_reader& reader);
[[nodiscard]] snapshot_header read_snapshots_header(record_reader& reader);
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
    std::string_view const word = reader.read_word();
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
    bool const is_complete = read_flag(reader);
    skeleton_solver::normalisation const normalisation = read_normalisation(reader);
    std::vector<located_loop_map> const loop_maps = read_loop_maps(reader, input);
    std::vector<located<skeleton_solver::diagnostic>> const diagnostics = read_diagnostics(reader);
    graph_constants const constants = read_graph_constants(reader);
    snapshot_header const header = read_snapshots_header(reader);
    std::vector<skeleton_solver::graph> snapshots = read_snapshots(reader, header.count.value, constants);
    // A read that did not fail holds the one snapshot at least that read_snapshots_header requires.
    if (reader.has_failed())
    {
        return {};
    }
    check_loop_maps(reader, loop_maps, constants.num_exterior_nodes);
    check_elements(reader, diagnostics, snapshots.back());
    skeleton_solver::graph graph = snapshots.back();
    return skeleton_solver::stepped_solve_result{.snapshots = std::move(snapshots),
                                                 .result = {.graph = std::move(graph),
                                                            .diagnostics = copy_values(diagnostics),
                                                            .loop_maps = compose_loop_maps(loop_maps),
                                                            .normalisation = normalisation,
                                                            .complete = is_complete},
                                                 .first_failed_snapshot = header.first_failed};
}

graph_constants read_graph_constants(record_reader& reader)
{
    reader.take("exterior_nodes");
    int const num_exterior_nodes = read_count(reader);
    reader.take("exterior_weights");
    std::vector<double> weights = read_list(reader, read_number);
    if (std::cmp_not_equal(weights.size(), num_exterior_nodes))
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return graph_constants{.exterior_weights = std::move(weights),
                           .loops = read_loop_table(reader, num_exterior_nodes),
                           .num_exterior_nodes = num_exterior_nodes};
}

snapshot_header read_snapshots_header(record_reader& reader)
{
    reader.take("snapshots");
    int const count = read_count(reader);
    if (count == 0)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    std::optional<int> const failed = read_optional(reader, read_count);
    if (!failed)
    {
        return snapshot_header{.count = snapshot_count{count}, .first_failed = std::nullopt};
    }
    require_id(reader, *failed, make_ids_below(count), reader.get_line());
    return snapshot_header{.count = snapshot_count{count}, .first_failed = static_cast<std::size_t>(*failed)};
}
}
}
