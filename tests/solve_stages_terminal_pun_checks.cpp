#include "edge_ray_intersection.h"
#include "pair_snap.h"
#include "pun_check.h"
#include "solver_state.h"
#include "terminal_cases.h"
#include "terminal_solve.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::terminal_solution, position, offset, offset_rounding_bound);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::handle_pair));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::handle_triangle));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::snap_pair));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::intersect_edge_rays));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::solve_terminal_triangle));
