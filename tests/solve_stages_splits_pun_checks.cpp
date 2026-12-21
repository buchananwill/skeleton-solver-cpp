#include "arrival.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "pun_check.h"
#include "solver_state.h"
#include "split_events.h"
#include "split_offset.h"
#include "split_validation.h"
#include "wall_queries.h"

#include <skeleton_solver/graph.h>

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_vertex_at_offset));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_validating_segments));
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::split_offset, at, position, kind);
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_offset_via_incenter));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_offset_by_direct_strike));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_wall_basis));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::compute_rate_against_wall));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_split_via_bisector));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_split_from_wall));
