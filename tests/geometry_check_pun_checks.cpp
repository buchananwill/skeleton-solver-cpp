#include "geometry_checks.h"
#include "geometry_error_text.h"
#include "index_checks.h"
#include "pun_check.h"
#include "vector_finiteness.h"

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::check_projectable));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::check_offset));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::check_graph_shape));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::do_loops_tile));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_geometry_error));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_index_in));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_count_at_most));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_vector_finite));
