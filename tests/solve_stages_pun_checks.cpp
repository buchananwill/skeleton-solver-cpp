#include "arrival.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "graph_edits.h"
#include "pun_check.h"
#include "skeleton_solver/element_ids.h"
#include "solver_state.h"
#include "step_failure.h"
#include "wavefront_link_types.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::solver_tolerances, floor, lane, resolution);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::solver_state, graph, accepted, wavefront, memo, tolerances,
                             step_members, diagnostics);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::wavefront_links, clockwise, widdershins);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::linked_segment, from, to);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::collapse_sides, widdershins, clockwise);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::arrival, distance, weight);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::colliding_edges, instigator, target);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::wavefront_segment, wall, from, to);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::collision_event, arrival, position, edges, intersection, type,
                             struck_segment);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::collision_memo, events);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::describe_step_failure));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_solver_state));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_exterior_graph));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_loop));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_adjacent_exterior_edge));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::count_exterior_steps));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_wall_loop));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_checked_loop));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::count_checked_exterior_steps));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::to_edge_id));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::to_exterior_id));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::to_node_id));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::to_slot));
SKELETON_SOLVER_CHECK_PARAMETERS(skeleton_solver::interior_edge const&(skeleton_solver::graph const&,
                                                                       skeleton_solver::edge_id));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_clockwise_parent));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_widdershins_parent));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_weight));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_source_position));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_edge_ray));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_interior_edge));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::get_edge_rank));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_reflex));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_accepted));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_live_bisector));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::add_in_edges));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::add_in_edge));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::attach_edge));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::terminate_edges_at_point));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::cross_wire));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::accept_edges));
