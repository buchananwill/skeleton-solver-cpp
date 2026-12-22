#include "diagnostic_construction.h"
#include "parallel_closure.h"
#include "pun_check.h"
#include "solver_state.h"
#include "terminal_ladder.h"

#include <skeleton_solver/graph.h>

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_diagnostic));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_distinct_parents));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_colliding_edges));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::close_edges));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_degenerate_closure));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_parallel_closure));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::climb_terminal_ladder));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::apply_closure));
