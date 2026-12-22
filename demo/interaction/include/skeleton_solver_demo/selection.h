#pragma once

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>

#include <variant>

namespace skeleton_solver_demo
{
struct loop_vertex
{
    skeleton_solver::loop_index loop;
    skeleton_solver::input_vertex_index vertex;

    friend bool operator==(loop_vertex, loop_vertex) = default;
};

struct loop_edge
{
    skeleton_solver::loop_index loop;
    skeleton_solver::input_edge_index edge;

    friend bool operator==(loop_edge, loop_edge) = default;
};

using selection = std::variant<std::monostate, skeleton_solver::loop_index, loop_vertex, loop_edge,
                               skeleton_solver::node_id, skeleton_solver::edge_id>;
}
