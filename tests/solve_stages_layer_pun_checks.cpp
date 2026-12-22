#include "layer.h"
#include "layer_resolution.h"
#include "pun_check.h"
#include "solver_state.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::layer_resolution, events, merges);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::handle_layer));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::resolve_layer_events));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::resolve_pairwise));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::resolve_whole));
