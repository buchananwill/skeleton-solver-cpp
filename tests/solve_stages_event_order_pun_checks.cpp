#include "collision_event.h"
#include "event_order.h"
#include "event_precedence.h"
#include "pun_check.h"
#include "solver_state.h"

// Decision 51 exempts one list of this file, compare_edge_ids: two colliding edge pairs of one operation.
namespace skeleton_solver_tests
{
template <>
inline constexpr bool is_exempt<skeleton_solver::detail::colliding_edges, skeleton_solver::detail::colliding_edges> =
    true;
}

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::bisector_distance, bisector, distance);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::compare_edge_ids));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_earliest_moment));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::order_pairwise_events));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::read_distance_table));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::order_by_precedence_in_group));
