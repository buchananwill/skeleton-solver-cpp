#include "layer_births.h"
#include "layer_children.h"
#include "layer_links.h"
#include "pun_check.h"
#include "solver_state.h"
#include "step_input.h"
#include "unaccepted_edges.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::layer_births, outgoing, partitions);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::step_input, members);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::bear_births));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_unaccepted));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::order_child_steps));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_children_of_one_ring));
