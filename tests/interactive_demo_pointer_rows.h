#pragma once

#include <skeleton_solver/vector2.h>

#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_tests::detail
{
// A coordinate whose square is not finite.
inline constexpr double far_beyond = 1e200;

// An 880 by 880 canvas at this scale, centred on this point of the caller's.
[[nodiscard]] skeleton_solver_demo::canvas_view make_pointer_view(skeleton_solver_demo::points_per_length scale,
                                                                  skeleton_solver::vector2 centre);
// The pointer view that draws the starting input at unit size.
[[nodiscard]] skeleton_solver_demo::canvas_view make_starting_view();
// Where the view draws the caller's point, as the rows state their pointers in the caller's units.
[[nodiscard]] skeleton_solver_demo::canvas_point to_canvas(skeleton_solver_demo::canvas_view view,
                                                           skeleton_solver::vector2 point);
}
