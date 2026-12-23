#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <optional>
#include <skeleton_solver_demo/vertex_box.h>
#include <span>

namespace skeleton_solver_demo
{
void append_finite_vertices(std::span<skeleton_solver::vector2 const> loop, finite_vertices& finite)
{
    std::ranges::copy_if(loop, std::back_inserter(finite.value), [](skeleton_solver::vector2 vertex) {
        return std::isfinite(vertex.x) && std::isfinite(vertex.y);
    });
}

std::optional<vertex_box> find_vertex_box(std::span<skeleton_solver::vector2 const> vertices)
{
    if (vertices.empty())
    {
        return std::nullopt;
    }
    return vertex_box{
        .least = least_corner{{.x = std::ranges::min_element(vertices, {}, &skeleton_solver::vector2::x)->x,
                               .y = std::ranges::min_element(vertices, {}, &skeleton_solver::vector2::y)->y}},
        .greatest = greatest_corner{{.x = std::ranges::max_element(vertices, {}, &skeleton_solver::vector2::x)->x,
                                     .y = std::ranges::max_element(vertices, {}, &skeleton_solver::vector2::y)->y}}};
}
}
