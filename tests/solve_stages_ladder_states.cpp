#include "solve_stages_ladder_states.h"

#include "solve_stages_checks.h"
#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::solver_state;

solver_state make_ladder_state(ladder_setup const& setup)
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    for (skeleton_solver::vector2 const& position : setup.hand_nodes)
    {
        add_hand_node(state.graph, position);
    }
    for (ladder_bisector const& born : setup.bisectors)
    {
        add_hand_bisector(state,
                          hand_bisector{.source = node_id{born.source_node},
                                        .clockwise_parent = clockwise_parent_id{edge_id{born.clockwise_wall}},
                                        .widdershins_parent = widdershins_parent_id{edge_id{born.widdershins_wall}},
                                        .basis = born.basis});
    }
    return state;
}

std::vector<edge_id> make_edge_ids(std::vector<int> const& numbers)
{
    std::vector<edge_id> ids;
    for (int const number : numbers)
    {
        ids.push_back(edge_id{number});
    }
    return ids;
}
}
