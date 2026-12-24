#include "layer_links.h"
#include "pun_check.h"
#include "solver_state.h"
#include "third_fronts.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::wall_meeting, position, source);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::meets_third_front));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_facing_gap));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_third_front));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::bear_merge_on_wall));
