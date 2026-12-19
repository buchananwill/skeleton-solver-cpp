#include "causality_check.h"
#include "pun_check.h"
#include "wall_time.h"

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_wall_segment));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::distance_to_wall_line));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::inward_distance_from_wall));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_dating_wall));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_causality_violations));
