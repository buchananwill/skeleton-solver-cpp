#include "solve_stages_causality_scenes.h"

#include "solve_stages_checks.h"
#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::solver_state;

graph make_offset_scene(double target_x)
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const from = add_hand_node(state.graph, point(0.5, 1));
    node_id const to = add_hand_node(state.graph, point(target_x, 1.25));
    edge_id const run = add_hand_bisector(state, hand_bisector{.source = from,
                                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                               .basis = point(0, 1)});
    connect_hand_edge(state.graph, run, to);
    return std::move(state.graph);
}

graph make_weighted_offset_scene()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    state.graph.exterior_weights = {1, 1, 2, 1};
    node_id const from = add_hand_node(state.graph, point(0.5, 1));
    node_id const to = add_hand_node(state.graph, point(1.25, 1.5));
    edge_id const slow_to_fast =
        add_hand_bisector(state, hand_bisector{.source = from,
                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(0, 1)});
    edge_id const from_corner =
        add_hand_bisector(state, hand_bisector{.source = node_id{2},
                                               .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(-1, 0)});
    connect_hand_edge(state.graph, from_corner, to);
    connect_hand_edge(state.graph, slow_to_fast, to);
    return std::move(state.graph);
}

graph make_exterior_target_scene()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const from = add_hand_node(state.graph, point(0.5, 1));
    edge_id const run = add_hand_bisector(state, hand_bisector{.source = from,
                                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                               .basis = point(1, 0)});
    connect_hand_edge(state.graph, run, node_id{2});
    return std::move(state.graph);
}

graph make_clearance_scene(double x, std::vector<double> weights)
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    state.graph.exterior_weights = std::move(weights);
    node_id const to = add_hand_node(state.graph, point(x, 1));
    edge_id const run = add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                               .basis = point(1, 0)});
    connect_hand_edge(state.graph, run, to);
    return std::move(state.graph);
}

graph make_holed_clearance_scene()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    node_id const to = add_hand_node(state.graph, point(3, 3.5));
    edge_id const run = add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                               .basis = point(1, 0)});
    connect_hand_edge(state.graph, run, to);
    return std::move(state.graph);
}

graph make_direction_scene(travel_end end, skeleton_solver::vector2 basis)
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const from = add_hand_node(state.graph, point(0.5, 1.25));
    node_id const to = add_hand_node(state.graph, end.value);
    edge_id const run = add_hand_bisector(state, hand_bisector{.source = from,
                                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                               .basis = basis});
    connect_hand_edge(state.graph, run, to);
    return std::move(state.graph);
}

graph make_rate_scene(clockwise_parent_id clockwise, widdershins_parent_id widdershins, skeleton_solver::vector2 basis)
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                           .clockwise_parent = clockwise,
                                           .widdershins_parent = widdershins,
                                           .basis = basis});
    return std::move(state.graph);
}

graph make_all_oracles_scene()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const offset_from = add_hand_node(state.graph, point(0.5, 1));
    node_id const offset_to = add_hand_node(state.graph, point(0.4, 1.5));
    node_id const direction_from = add_hand_node(state.graph, point(0.5, 1.25));
    node_id const direction_to = add_hand_node(state.graph, point(0.5, 0.75));
    node_id const too_far_in = add_hand_node(state.graph, point(1.75, 1));
    add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                           .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{1}},
                                           .basis = point(-1, 0)});
    edge_id const offset_edge =
        add_hand_bisector(state, hand_bisector{.source = offset_from,
                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(0, 1)});
    edge_id const direction_edge =
        add_hand_bisector(state, hand_bisector{.source = direction_from,
                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(0, 1)});
    edge_id const clearance_edge =
        add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(1, 0)});
    add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                           .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{1}},
                                           .basis = point(-1, 0)});
    connect_hand_edge(state.graph, offset_edge, offset_to);
    connect_hand_edge(state.graph, direction_edge, direction_to);
    connect_hand_edge(state.graph, clearance_edge, too_far_in);
    return std::move(state.graph);
}

graph make_untargeted_scene()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const from = add_hand_node(state.graph, point(0.5, 1));
    edge_id const run = add_hand_bisector(state, hand_bisector{.source = from,
                                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                               .basis = point(0, 1)});
    state.graph.nodes[static_cast<std::size_t>(from.value)].out_edges.value.push_back(run);
    return std::move(state.graph);
}

graph make_undated_target_scene()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const from = add_hand_node(state.graph, point(0.5, 1));
    node_id const to = add_hand_node(state.graph, point(0.4, 1.5));
    edge_id const run = add_hand_bisector(state, hand_bisector{.source = from,
                                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                               .basis = point(0, 1)});
    connect_hand_edge(state.graph, run, to);
    state.graph.nodes[static_cast<std::size_t>(to.value)].in_edges.value.clear();
    return std::move(state.graph);
}

graph make_target_past_table_scene()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const from = add_hand_node(state.graph, point(0.5, 1));
    edge_id const run = add_hand_bisector(state, hand_bisector{.source = from,
                                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                               .basis = point(0, 1)});
    state.graph.edges[static_cast<std::size_t>(run.value)].target = node_id{99};
    state.graph.nodes[static_cast<std::size_t>(from.value)].out_edges.value.push_back(run);
    return std::move(state.graph);
}

graph make_source_past_table_scene()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    node_id const to = add_hand_node(state.graph, point(0.5, 1.5));
    edge_id const run = add_hand_bisector(state, hand_bisector{.source = node_id{99},
                                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                               .basis = point(0, 1)});
    state.graph.edges[static_cast<std::size_t>(run.value)].target = to;
    state.graph.nodes[static_cast<std::size_t>(to.value)].in_edges.value.push_back(run);
    return std::move(state.graph);
}
}
