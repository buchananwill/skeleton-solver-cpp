#include "solve_stages_split_states.h"

#include "boundary.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;

[[nodiscard]] solver_state make_strip_state();
void add_downward_ends(solver_state& state);

solver_state make_strike_state(vector2 instigator_basis)
{
    solver_state state = make_strip_state();
    add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                           .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                           .basis = instigator_basis});
    add_downward_ends(state);
    link_ring(state, {5, 6});
    return state;
}

solver_state make_two_segment_strike_state()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    add_downward_ends(state);
    link_ring(state, {7, 8});
    return state;
}

solver_state make_reversed_reach_state()
{
    solver_state state = make_strip_state();
    add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                           .clockwise_parent = clockwise_parent_id{edge_id{3}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                           .basis = point(-0.25, 0.5)});
    add_hand_bisector(state, hand_bisector{.source = node_id{1},
                                           .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                           .basis = point(-0.5, -0.5)});
    add_hand_bisector(state, hand_bisector{.source = node_id{2},
                                           .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{1}},
                                           .basis = point(0, -1)});
    link_ring(state, {5, 6});
    return state;
}

edge_id add_secondary_instigator(solver_state& state)
{
    node_id const source = add_hand_node(state.graph, point(1, 0));
    return add_hand_bisector(state, hand_bisector{.source = source,
                                                  .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                  .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                  .basis = point(0.5, 0.5)});
}

edge_id add_instigator_beside_wall_source(solver_state& state)
{
    node_id const source = add_hand_node(state.graph, point(0, 1.9999995));
    return add_hand_bisector(state, hand_bisector{.source = source,
                                                  .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                  .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                  .basis = point(-1, 1e-9)});
}

solver_state make_l_split_state()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_l_boundary());
    // Node e has the clockwise parent wall e and the widdershins parent the wall before it.
    std::vector<vector2> const bases{point(0.5, 0.5),   point(0.5, -0.5),  point(-0.5, -0.5),
                                     point(-0.5, -0.5), point(-0.5, -0.5), point(-0.5, 0.5)};
    for (int node = 0; node < 6; ++node)
    {
        add_hand_bisector(state, hand_bisector{.source = node_id{node},
                                               .clockwise_parent = clockwise_parent_id{edge_id{node}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{(node + 5) % 6}},
                                               .basis = bases[static_cast<std::size_t>(node)]});
    }
    link_ring(state, {6, 7, 8, 9, 10, 11});
    return state;
}

solver_state make_strip_state()
{
    prepared_boundary strip = make_square_boundary();
    strip.vertices = {point(0, 0), point(0, 2), point(8, 2), point(8, 0)};
    return skeleton_solver::detail::make_solver_state(strip);
}

void add_downward_ends(solver_state& state)
{
    add_hand_bisector(state, hand_bisector{.source = node_id{1},
                                           .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                           .basis = point(0, -1)});
    add_hand_bisector(state, hand_bisector{.source = node_id{2},
                                           .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{1}},
                                           .basis = point(0, -1)});
}
}
