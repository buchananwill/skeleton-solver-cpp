#include "geometry_scenes.h"

#include "exterior_graph.h"
#include "solve_stages_checks.h"
#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_result.h>

#include <utility>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::widdershins_parent_id;

graph make_square_graph()
{
    return skeleton_solver::detail::make_exterior_graph(make_square_boundary());
}

graph make_square_graph_with_bisector()
{
    skeleton_solver::detail::solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                           .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                           .basis = point(1, 0)});
    return std::move(state.graph);
}

graph make_holed_graph()
{
    return skeleton_solver::detail::make_exterior_graph(make_holed_boundary());
}

skeleton_solver::solve_result make_result(graph solved, completeness state)
{
    return skeleton_solver::solve_result{.graph = std::move(solved),
                                         .diagnostics = {},
                                         .loop_maps = {},
                                         .normalisation = skeleton_solver::normalisation{},
                                         .complete = state == completeness::complete};
}
}
