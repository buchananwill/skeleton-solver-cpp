#include "solve_stages_pricing_states.h"

#include "edge_queries.h"
#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_split_states.h"
#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <utility>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::solver_state;

void set_wall_weights(solver_state& state, wall_weights weights)
{
    state.graph.exterior_weights[0] = weights.wall_zero.value;
    state.graph.exterior_weights[1] = weights.wall_one.value;
    state.graph.exterior_weights[2] = weights.wall_two.value;
}

solver_state make_corner_pair_state(vector2 instigator_basis, vector2 target_basis)
{
    return make_ladder_state({.hand_nodes = {},
                              .bisectors = {make_vertex_zero_bisector(instigator_basis),
                                            hand_bisector{.source = node_id{1},
                                                          .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                                          .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                                          .basis = target_basis}}});
}

solver_state make_crossing_state()
{
    return make_corner_pair_state(point(0.5, 0.5), point(0.5, -0.5));
}

solver_state make_diverging_state()
{
    return make_corner_pair_state(point(0.5, 0.5), point(-0.5, 0.5));
}

solver_state make_negative_pair_state()
{
    return make_ladder_state({.hand_nodes = {},
                              .bisectors = {make_vertex_zero_bisector(point(-0.5, 0.5)),
                                            hand_bisector{.source = node_id{1},
                                                          .clockwise_parent = clockwise_parent_id{edge_id{3}},
                                                          .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                                          .basis = point(-0.5, -0.5)}}});
}

solver_state make_collinear_state()
{
    return make_ladder_state({.hand_nodes = {},
                              .bisectors = {make_vertex_zero_bisector(point(0.5, 0.5)),
                                            hand_bisector{.source = node_id{2},
                                                          .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                                          .widdershins_parent = widdershins_parent_id{edge_id{1}},
                                                          .basis = point(0.5, 0.5)}}});
}

solver_state make_head_on_state()
{
    return make_ladder_state({.hand_nodes = {point(4, 2)},
                              .bisectors = {hand_bisector{.source = node_id{1},
                                                          .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                          .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                          .basis = point(1, 0)},
                                            hand_bisector{.source = node_id{4},
                                                          .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                                          .widdershins_parent = widdershins_parent_id{edge_id{1}},
                                                          .basis = point(-1, 0)}}});
}

solver_state make_turned_wall_state(vector2 target_basis)
{
    solver_state state = make_head_on_state();
    state.graph = make_scene_with_wall_basis(std::move(state.graph), exterior_id{2}, point(0, 1));
    skeleton_solver::detail::get_edge(state.graph, edge_id{5}).basis = target_basis;
    return state;
}

solver_state make_weighted_cancelling_state()
{
    solver_state state = make_turned_wall_state(point(-2, 0));
    set_wall_weights(state, {.wall_zero{1}, .wall_two{2}});
    return state;
}

solver_state make_bound_state(wall_two_weight second_weight)
{
    solver_state state = make_turned_wall_state(point(-1, 0));
    set_wall_weights(state, {.wall_zero{1 - 0x1p-51}, .wall_two = second_weight});
    return state;
}

solver_state make_cancelling_state()
{
    return make_ladder_state({.hand_nodes = {},
                              .bisectors = {hand_bisector{.source = node_id{1},
                                                          .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                          .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                          .basis = point(1, 0)},
                                            hand_bisector{.source = node_id{2},
                                                          .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                          .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                          .basis = point(-1, 0)}}});
}

solver_state make_zero_rate_state()
{
    return make_ladder_state({.hand_nodes = {},
                              .bisectors = {make_vertex_zero_bisector(point(0, 0.5)),
                                            hand_bisector{.source = node_id{2},
                                                          .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                                          .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                                          .basis = point(-0.5, 0)}}});
}

solver_state make_double_strike_state()
{
    solver_state state = make_strip_state();
    add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                           .clockwise_parent = clockwise_parent_id{edge_id{3}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                           .basis = point(0.5, 0.5)});
    add_hand_bisector(state, hand_bisector{.source = node_id{1},
                                           .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                           .basis = point(0, -1)});
    add_hand_bisector(state, hand_bisector{.source = node_id{2},
                                           .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{1}},
                                           .basis = point(-0.5, 0.5)});
    add_hand_bisector(state, hand_bisector{.source = node_id{3},
                                           .clockwise_parent = clockwise_parent_id{edge_id{3}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{2}},
                                           .basis = point(-0.5, -0.5)});
    link_ring(state, {5, 6, 7});
    return state;
}

solver_state make_broken_double_strike_state()
{
    solver_state state = make_double_strike_state();
    set_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{7});
    return state;
}
}
