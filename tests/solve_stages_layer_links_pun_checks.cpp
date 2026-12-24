#include "layer_links.h"
#include "merge_types.h"
#include "pun_check.h"
#include "solver_state.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::pending_birth, born, links, is_pending);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::division, wall, position, after);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::layer_links, births, clockwise_successors, widdershins_successors,
                             divisions);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::split_strike, instigator, segment, position);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::merge_gap, last_arrival, first_departure, clockwise_wall,
                             widdershins_wall);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::wall_cut, gap, segment, position);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::link_pair_collapse));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::link_vertex_to_vertex));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::link_split));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::link_merge_gap));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::link_merge_gap_on_wall));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::link_birth));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::measure_partition_arc));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_births_closed_at_one_node));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_droppable_births));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::settle_layer));
