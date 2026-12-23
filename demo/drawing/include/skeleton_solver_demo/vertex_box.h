#pragma once

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver_demo
{
using least_corner = skeleton_solver::strong_value<struct least_corner_tag, skeleton_solver::vector2>;
using greatest_corner = skeleton_solver::strong_value<struct greatest_corner_tag, skeleton_solver::vector2>;
using finite_vertices =
    skeleton_solver::strong_value<struct finite_vertices_tag, std::vector<skeleton_solver::vector2>>;

struct vertex_box
{
    least_corner least;
    greatest_corner greatest;
};

// Appends the vertices that have two finite coordinates, in order.
void append_finite_vertices(std::span<skeleton_solver::vector2 const> loop, finite_vertices& finite);

// The box of vertices that are all finite, nothing where there is none.
[[nodiscard]] std::optional<vertex_box> find_vertex_box(std::span<skeleton_solver::vector2 const> vertices);
}
