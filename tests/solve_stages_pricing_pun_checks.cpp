#include "collision.h"
#include "collision_event.h"
#include "pun_check.h"
#include "solver_state.h"

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::collide_interior_edges));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_or_compute_collision));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::price_head_on_pair));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_best_collision));
