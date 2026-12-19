#include "collision_event.h"
#include "event_order.h"
#include "pun_check.h"
#include "solver_state.h"

// Decision 51's four exempt lists: two colliding edge pairs of one operation share a type.
namespace skeleton_solver_tests
{
template <>
inline constexpr bool is_exempt<skeleton_solver::detail::colliding_edges, skeleton_solver::detail::colliding_edges> =
    true;
}

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::compare_edge_ids));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_earliest_moment));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::order_pairwise_events));
