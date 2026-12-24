#include "collision_event.h"
#include "layer_births.h"
#include "pun_check.h"
#include "ring_children.h"
#include "solver_state.h"
#include "step_input.h"

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_layer_time));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_children_of_several_rings));
