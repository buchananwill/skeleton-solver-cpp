#include "arrival.h"
#include "arrivals.h"
#include "pun_check.h"

#include <skeleton_solver/graph.h>

// Decision 51's four exempt lists: two arrivals of one operation share a type.
namespace skeleton_solver_tests
{
template <>
inline constexpr bool is_exempt<skeleton_solver::detail::arrival, skeleton_solver::detail::arrival> = true;
}

// The checked lists take a graph, which arrivals.h only forward-declares, and the check needs it complete.
static_assert(sizeof(skeleton_solver::graph) > 0);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_time));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_source_offset));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_arrival));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_birth_arrival));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_node_birth_arrival));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_later_arrival));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::compare_arrivals));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::do_arrivals_share_moment));
