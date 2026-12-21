#include "solve_stages_ladder_states.h"

#include "solve_stages_checks.h"
#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::solver_state;

solver_state make_ladder_state(ladder_setup const& setup)
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    for (vector2 const& position : setup.hand_nodes)
    {
        add_hand_node(state.graph, position);
    }
    for (hand_bisector const& born : setup.bisectors)
    {
        add_hand_bisector(state, born);
    }
    return state;
}

hand_bisector make_parallel_parented(node_id source, vector2 basis)
{
    return hand_bisector{.source = source,
                         .clockwise_parent = clockwise_parent_id{edge_id{0}},
                         .widdershins_parent = widdershins_parent_id{edge_id{2}},
                         .basis = basis};
}
}
