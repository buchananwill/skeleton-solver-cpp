#pragma once

#include <skeleton_solver/element_ids.h>

#include <optional>

namespace skeleton_solver
{
struct solve_result;
}

namespace skeleton_solver_demo
{
struct loop_edge;
struct loop_vertex;
}

namespace skeleton_solver_demo::detail
{
struct solved_vertex
{
    std::optional<skeleton_solver::node_id> node; // empty where the solve removed the vertex
};

// What the result's loop map says of an input vertex or edge, or nothing where the map does not hold it.
[[nodiscard]] std::optional<solved_vertex> find_solved_vertex(skeleton_solver::solve_result const& result,
                                                              loop_vertex vertex);
[[nodiscard]] std::optional<skeleton_solver::edge_id> find_solved_edge(skeleton_solver::solve_result const& result,
                                                                       loop_edge edge);
}
