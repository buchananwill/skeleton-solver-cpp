#pragma once

#include <skeleton_solver/stepped_solve_result.h>

namespace skeleton_solver_oracle::detail
{
// A recorded result as the solve settles its own: a -0 component as +0 and a max_offset of inf as absent (DIFF-70).
[[nodiscard]] skeleton_solver::stepped_solve_result
read_recorded_result(skeleton_solver::stepped_solve_result recorded);
}
