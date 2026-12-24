#include "collision_event.h"
#include "layer_births.h"
#include "membership.h"
#include "pun_check.h"
#include "ring_children.h"
#include "solver_state.h"
#include "step_input.h"

#include <skeleton_solver/element_ids.h>

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_layer_time));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::close_rings_into_children));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_values_outside<skeleton_solver::edge_id>));
