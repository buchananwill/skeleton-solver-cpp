#include "layer.h"
#include "pun_check.h"
#include "solver_state.h"
#include "step_driver.h"
#include "wavefront_links.h"

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::advance_steps));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_rings));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::handle_layer));
