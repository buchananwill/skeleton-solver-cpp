#include "pun_check.h"
#include "solve_pipeline.h"
#include "solve_summary.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_options.h>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::solve_reports, boundary, failures, solver, causality, holed);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::solve_observed));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_holed_reports));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::gather_diagnostics));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_complete));
