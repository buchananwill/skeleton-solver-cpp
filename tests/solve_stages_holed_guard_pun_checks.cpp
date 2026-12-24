#include "holed_guard.h"
#include "pun_check.h"

#include <skeleton_solver/graph.h>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::wall_reading, distance, weight);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::measure_gap_on_faster_wall));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_holed_violations));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_violations_if_holed));
