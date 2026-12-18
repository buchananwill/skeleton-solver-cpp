#pragma once

#include "located.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>

#include <array>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver
{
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

// Every diagnostic kind by the word the files spell it with, in the order the kinds are declared.
inline constexpr std::array<std::pair<std::string_view, skeleton_solver::diagnostic_kind>, 13> diagnostic_names{{
    {"winding_normalised", skeleton_solver::diagnostic_kind::winding_normalised},
    {"vertices_canonicalised", skeleton_solver::diagnostic_kind::vertices_canonicalised},
    {"step_failure", skeleton_solver::diagnostic_kind::step_failure},
    {"unresolved_edges", skeleton_solver::diagnostic_kind::unresolved_edges},
    {"coaxial_completion", skeleton_solver::diagnostic_kind::coaxial_completion},
    {"causality_violation", skeleton_solver::diagnostic_kind::causality_violation},
    {"simultaneous_across_rings", skeleton_solver::diagnostic_kind::simultaneous_across_rings},
    {"multi_ring_step_refused", skeleton_solver::diagnostic_kind::multi_ring_step_refused},
    {"holed_topology_violation", skeleton_solver::diagnostic_kind::holed_topology_violation},
    {"holed_equal_time_violation", skeleton_solver::diagnostic_kind::holed_equal_time_violation},
    {"holed_time_order_violation", skeleton_solver::diagnostic_kind::holed_time_order_violation},
    {"holed_planarity_violation", skeleton_solver::diagnostic_kind::holed_planarity_violation},
    {"holed_unculled_self_loop", skeleton_solver::diagnostic_kind::holed_unculled_self_loop},
}};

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
[[nodiscard]] std::vector<skeleton_solver::loop> read_loop_table(record_reader& reader, int num_exterior_nodes);

// References into the graph are checked apart, as the caller learns its counts only later.
void check_loop_maps(record_reader& reader, std::vector<located_loop_map> const& maps, int num_exterior_nodes);
void check_elements(record_reader& reader, std::vector<located<skeleton_solver::diagnostic>> const& diagnostics,
                    skeleton_solver::graph const& final_graph);
[[nodiscard]] std::vector<skeleton_solver::loop_map> compose_loop_maps(std::vector<located_loop_map> const& maps);
}
