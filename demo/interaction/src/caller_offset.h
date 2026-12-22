#pragma once

#include <skeleton_solver/vector2.h>

#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo::detail
{
// The caller's point that the canvas draws this far from where it draws `from`, at this scale.
[[nodiscard]] skeleton_solver::vector2 move_by_offset(skeleton_solver::vector2 from, canvas_offset moved,
                                                      points_per_length scale);
}
