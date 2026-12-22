#pragma once

namespace skeleton_solver_demo
{
struct canvas_size;
}

namespace skeleton_solver_demo::detail
{
[[nodiscard]] bool is_positive_finite(double value);
// Whether a canvas of this size has points to draw on.
[[nodiscard]] bool has_area(canvas_size size);
}
