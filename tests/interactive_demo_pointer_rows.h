#pragma once

#include <skeleton_solver/vector2.h>

#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_tests::detail
{
// An 880 by 880 canvas at this scale, centred on this point of the caller's.
[[nodiscard]] skeleton_solver_demo::canvas_view make_pointer_view(skeleton_solver_demo::points_per_length scale,
                                                                  skeleton_solver::vector2 centre);
// Where the view draws the caller's point, as the rows state their pointers in the caller's units.
[[nodiscard]] skeleton_solver_demo::canvas_point to_canvas(skeleton_solver_demo::canvas_view view,
                                                           skeleton_solver::vector2 point);
}
