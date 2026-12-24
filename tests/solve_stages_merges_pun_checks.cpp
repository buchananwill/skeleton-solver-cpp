#include "merge_types.h"
#include "pun_check.h"
#include "solver_state.h"
#include "third_fronts.h"
#include "vertex_event.h"
#include "whole_events.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::ring_arrivals, ring, arrivals);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::third_front_cut, gaps, facing, segment);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::third_front, splits, cut);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::merge_termination, arrivals, node);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::whole_merge, merge, placement, meeting);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_contiguous_runs));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_merge_gaps));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::bear_gaps));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::bear_merge));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_whole_events));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::attach_third_fronts));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::bear_whole_merge));
