#pragma once

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver
{
struct graph;
}

namespace skeleton_solver_demo
{
struct session;
struct loop_vertex;
struct loop_edge;
}

namespace skeleton_solver_demo::detail
{
using inspection_lines = std::vector<std::string>;

// The weight of the exterior edge with this id, or nothing where the id names no exterior edge of the graph.
[[nodiscard]] std::optional<double> find_exterior_weight(skeleton_solver::graph const& stepped,
                                                         skeleton_solver::edge_id selected);

[[nodiscard]] inspection_lines inspect(session const& shown, std::monostate);
[[nodiscard]] inspection_lines inspect(session const& shown, skeleton_solver::loop_index selected);
[[nodiscard]] inspection_lines inspect(session const& shown, loop_vertex selected);
[[nodiscard]] inspection_lines inspect(session const& shown, loop_edge selected);
[[nodiscard]] inspection_lines inspect(session const& shown, skeleton_solver::node_id selected);
[[nodiscard]] inspection_lines inspect(session const& shown, skeleton_solver::edge_id selected);
}
