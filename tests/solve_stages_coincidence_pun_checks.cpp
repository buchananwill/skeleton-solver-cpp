#include "coincident_events.h"
#include "collision_event.h"
#include "pun_check.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::coincident_merge, position, edges, anchor);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::cluster_merges));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_sited_positions));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::do_merges_share_an_edge));
