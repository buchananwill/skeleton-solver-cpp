#include "pun_check.h"
#include "solver_state.h"
#include "terminal_cases.h"
#include "terminal_solve.h"

#include <skeleton_solver/graph.h>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::terminal_solution, position, offset, offset_rounding_bound);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::handle_pair));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::handle_triangle));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::determinant3));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::solve_terminal_point));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::solve_terminal_triangle));
