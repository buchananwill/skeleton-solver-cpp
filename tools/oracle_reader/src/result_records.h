#pragma once

#include "located.h"

#include <skeleton_solver/element_ids.h>

#include <optional>
#include <vector>

namespace skeleton_solver
{
struct diagnostic;
struct graph;
struct input_refusal;
struct loop;
struct loop_map;
struct normalisation;
}

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_oracle::detail
{
class record_reader;

// A loop map with the line of each of its id records, whose references are checked once the counts are known.
struct located_loop_map
{
    located<std::vector<std::optional<skeleton_solver::node_id>>> vertex_to_node;
    located<std::vector<skeleton_solver::edge_id>> edge_to_edge;
    bool reversed{};
};

// The records of a public result and of a refusal.
[[nodiscard]] skeleton_solver::input_refusal read_refusal(record_reader& reader, case_input const& input);
[[nodiscard]] skeleton_solver::normalisation read_normalisation(record_reader& reader);
[[nodiscard]] std::vector<located_loop_map> read_loop_maps(record_reader& reader, case_input const& input);
[[nodiscard]] std::vector<located<skeleton_solver::diagnostic>> read_diagnostics(record_reader& reader);
[[nodiscard]] std::vector<skeleton_solver::loop> read_loop_table(record_reader& reader, int vertex_bound);
// The `exterior_weights` record, which holds one weight for each exterior edge.
[[nodiscard]] std::vector<double> read_exterior_weights(record_reader& reader, int count);

// References into the graph are checked apart, as the caller learns its counts only later.
void check_loop_maps(record_reader& reader, std::vector<located_loop_map> const& maps, int num_exterior_nodes);
void check_elements(record_reader& reader, std::vector<located<skeleton_solver::diagnostic>> const& diagnostics,
                    skeleton_solver::graph const& final_graph);
[[nodiscard]] std::vector<skeleton_solver::loop_map> compose_loop_maps(std::vector<located_loop_map> const& maps);
}
