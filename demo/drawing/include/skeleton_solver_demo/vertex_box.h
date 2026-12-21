#pragma once

#include <skeleton_solver/vector2.h>

#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver_demo
{
struct vertex_box
{
    skeleton_solver::vector2 least;
    skeleton_solver::vector2 greatest;
};

// Appends the vertices that have two finite coordinates, in order.
void append_finite_vertices(std::span<skeleton_solver::vector2 const> loop,
                            std::vector<skeleton_solver::vector2>& finite);

// The box of vertices that are all finite, nothing where there is none.
[[nodiscard]] std::optional<vertex_box> find_vertex_box(std::span<skeleton_solver::vector2 const> vertices);
}
