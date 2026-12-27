#include "pun_check.h"
#include "wall_runs.h"

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::group_runs));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::merge_short_runs));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::compute_interior_angle));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::compute_wall_length));
