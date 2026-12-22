#include "arrival.h"
#include "arrivals.h"
#include "pun_check.h"

#include <skeleton_solver/graph.h>

// Decision 51 exempts four lists of this file, compare_arrivals, compare_by_arrival, get_later_arrival and
// do_arrivals_share_moment, each of two arrivals of one operation, which share a type.
namespace skeleton_solver_tests
{
template <>
inline constexpr bool is_exempt<skeleton_solver::detail::arrival, skeleton_solver::detail::arrival> = true;
}

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_time));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_source_offset));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_arrival));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_arrival_since_birth));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_birth_arrival));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_node_birth_arrival));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_later_arrival));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::compare_arrivals));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::do_arrivals_share_moment));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::compare_by_arrival));
