#include "causality_scenes.h"

#include "boundary.h"
#include "causality_states.h"
#include "solver_state.h"
#include "stage_states.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::detail::solver_state;

solver_state make_offset_scene(double target_x)
{
    solver_state state = make_square_state_with_bisectors(0);
    node_id const from = add_hand_node(state.graph, point(0.5, 1));
    node_id const to = add_hand_node(state.graph, point(target_x, 1.5));
    edge_id const run = add_hand_arc(state, from, parents(0, 3), point(0, 1));
    connect_hand_edge(state.graph, run, to);
    return state;
}

solver_state make_weighted_offset_scene()
{
    solver_state state = make_square_state_with_bisectors(0);
    state.graph.exterior_weights = {1, 1, 2, 1};
    node_id const from = add_hand_node(state.graph, point(0.5, 1));
    node_id const to = add_hand_node(state.graph, point(1.25, 1.5));
    edge_id const slow_to_fast = add_hand_arc(state, from, parents(0, 3), point(0, 1));
    edge_id const from_corner = add_hand_arc(state, node_id{2}, parents(2, 3), point(-1, 0));
    connect_hand_edge(state.graph, from_corner, to);
    connect_hand_edge(state.graph, slow_to_fast, to);
    return state;
}

solver_state make_exterior_target_scene()
{
    solver_state state = make_square_state_with_bisectors(0);
    node_id const from = add_hand_node(state.graph, point(0.5, 1));
    edge_id const run = add_hand_arc(state, from, parents(0, 3), point(1, 0));
    connect_hand_edge(state.graph, run, node_id{2});
    return state;
}

solver_state make_clearance_scene(double x, std::vector<double> weights)
{
    solver_state state = make_square_state_with_bisectors(0);
    state.graph.exterior_weights = std::move(weights);
    node_id const to = add_hand_node(state.graph, point(x, 1));
    edge_id const run = add_hand_arc(state, node_id{0}, parents(0, 3), point(1, 0));
    connect_hand_edge(state.graph, run, to);
    return state;
}

solver_state make_holed_clearance_scene()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    node_id const to = add_hand_node(state.graph, point(3, 3.5));
    edge_id const run = add_hand_arc(state, node_id{0}, parents(0, 3), point(1, 0));
    connect_hand_edge(state.graph, run, to);
    return state;
}

solver_state make_direction_scene(travel_end end, skeleton_solver::vector2 basis)
{
    solver_state state = make_square_state_with_bisectors(0);
    node_id const from = add_hand_node(state.graph, point(0.5, 1.25));
    node_id const to = add_hand_node(state.graph, end.value);
    edge_id const run = add_hand_arc(state, from, parents(0, 3), basis);
    connect_hand_edge(state.graph, run, to);
    return state;
}

solver_state make_rate_scene(arc_parents between, skeleton_solver::vector2 basis)
{
    solver_state state = make_square_state_with_bisectors(0);
    static_cast<void>(add_hand_arc(state, node_id{0}, between, basis));
    return state;
}

solver_state make_all_oracles_scene()
{
    solver_state state = make_square_state_with_bisectors(0);
    node_id const offset_from = add_hand_node(state.graph, point(0.5, 1));
    node_id const offset_to = add_hand_node(state.graph, point(0.4, 1.5));
    node_id const direction_from = add_hand_node(state.graph, point(0.5, 1.25));
    node_id const direction_to = add_hand_node(state.graph, point(0.5, 0.75));
    node_id const too_far_in = add_hand_node(state.graph, point(1.75, 1));
    static_cast<void>(add_hand_arc(state, node_id{0}, parents(0, 1), point(-1, 0)));
    edge_id const offset_edge = add_hand_arc(state, offset_from, parents(0, 3), point(0, 1));
    edge_id const direction_edge = add_hand_arc(state, direction_from, parents(0, 3), point(0, 1));
    edge_id const clearance_edge = add_hand_arc(state, node_id{0}, parents(0, 3), point(1, 0));
    static_cast<void>(add_hand_arc(state, node_id{0}, parents(0, 1), point(-1, 0)));
    connect_hand_edge(state.graph, offset_edge, offset_to);
    connect_hand_edge(state.graph, direction_edge, direction_to);
    connect_hand_edge(state.graph, clearance_edge, too_far_in);
    return state;
}
}
