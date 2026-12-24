#include "flat_rings.h"
#include "pun_check.h"
#include "ring_components.h"
#include "solver_state.h"

// SSC.D327: a flat stretch runs from one plan node to another, so `from` and `to` share plan_node under CPS.R70's
// directed-edge exception.
namespace skeleton_solver_tests
{
template <>
inline constexpr bool is_exempt<skeleton_solver::detail::plan_node, skeleton_solver::detail::plan_node> = true;
}

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::flat_stretch, from, to, clockwise_wall, widdershins_wall);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::level_end, member, end);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::flat_ring_plan, ring, nodes, node_of, stretches, level_ends,
                             ridges);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_flat_ring_plan));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::close_flat_rings));
