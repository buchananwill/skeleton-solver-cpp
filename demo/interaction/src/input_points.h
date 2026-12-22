#pragma once

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/selection.h>
#include <vector>

namespace skeleton_solver_demo
{
struct solve_input;
}

namespace skeleton_solver_demo::detail
{
struct input_point
{
    loop_vertex vertex;
    std::optional<canvas_point> at; // nothing where the vertex cannot be mapped
};

// Every loop's vertices, loop by loop and each in the input's order.
[[nodiscard]] std::vector<input_point> make_input_points(solve_input const& input, canvas_view view);
}
