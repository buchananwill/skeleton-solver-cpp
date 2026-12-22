#pragma once

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/selection.h>
#include <vector>

namespace skeleton_solver_demo
{
struct solve_input;
enum class element_class;
}

namespace skeleton_solver_demo::detail
{
struct input_line
{
    loop_edge edge;
    element_class drawn_as{};
    std::optional<canvas_segment> ends; // nothing where an end cannot be mapped
};

// Every loop's edges, loop by loop and each in the input's order.
[[nodiscard]] std::vector<input_line> make_input_lines(solve_input const& input, canvas_view view);
}
