#include "collision_event.h"
#include "pun_check.h"
#include "solver_state.h"
#include "wall_time.h"
#include "whole_events.h"

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::are_walls_antiparallel));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_merge_event));
