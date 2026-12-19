#include "edge_queries.h"
#include "pun_check.h"
#include "solver_state.h"
#include "terminal_ladder.h"

#include <skeleton_solver/graph.h>

// The checked lists take these types, which the headers only forward-declare, and the check needs them complete.
static_assert(sizeof(skeleton_solver::graph) > 0);
static_assert(sizeof(skeleton_solver::detail::solver_state) > 0);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_editable_interior_edge));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_distinct_parents));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_degenerate_closure));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::climb_terminal_ladder));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::apply_closure));
