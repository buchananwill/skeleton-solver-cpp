#include "geometry_checks.h"
#include "geometry_environment.h"
#include "pun_check.h"

#include <tuple>

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_geometry_environment_supported));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::check_projectable));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::check_offset));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::check_graph_shape));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::do_loops_tile));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_geometry_error));
