#include "collision.h"
#include "collision_event.h"
#include "collision_handling.h"
#include "layer_events.h"
#include "layer_links.h"
#include "pun_check.h"
#include "solver_state.h"

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::create_collisions));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::select_layer_window));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::handle_collision_event));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::end_edge_at_position));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_split_event));
