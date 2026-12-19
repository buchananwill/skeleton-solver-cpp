#include "bisection.h"
#include "pun_check.h"
#include "solver_state.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::bisection, clockwise_parent, widdershins_parent, source);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::initialise_wavefront));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::create_bisector));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::bear_bisector));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::update_max_offset));
