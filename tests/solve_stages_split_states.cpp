#include "solve_stages_split_states.h"

#include "boundary.h"
#include "edge_queries.h"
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
[[nodiscard]] solver_state make_ringed_strip(hand_bisector instigator, vector2 from_basis);
void add_downward_ends(solver_state& state, vector2 from_basis);

solver_state make_strike_state(vector2 instigator_basis)
{
    return make_ringed_strip(hand_bisector{.source = node_id{0},
                                           .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                           .basis = instigator_basis},
                             point(0, -1));
}

solver_state make_two_segment_strike_state()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    add_downward_ends(state, point(0, -1));
    link_ring(state, {7, 8});
    return state;
}

solver_state make_reversed_reach_state()
{
    return make_ringed_strip(hand_bisector{.source = node_id{0},
                                           .clockwise_parent = clockwise_parent_id{edge_id{3}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                           .basis = point(-0.25, 0.5)},
                             point(-0.5, -0.5));
}

solver_state make_refused_first_segment_state()
{
    solver_state state = make_two_segment_strike_state();
    refuse_first_segment(state);
    return state;
}

solver_state make_broken_strike_state(vector2 instigator_basis)
{
    solver_state state = make_strike_state(instigator_basis);
    break_from_end_link(state);
    return state;
}

void break_from_end_link(solver_state& state)
{
    set_links(state, strike_from_end, clockwise_number{-1}, widdershins_number{strike_to_end.value});
}

void refuse_first_segment(solver_state& state)
{
    set_links(state, strike_instigator, clockwise_number{strike_from_end.value}, widdershins_number{-1});
}

solver_state make_turned_l_state()
{
    solver_state state = make_l_split_state();
    skeleton_solver::detail::get_edge(state.graph, edge_id{6}).basis = point(0.25, 0.5);
    return state;
}

solver_state make_l_split_state()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_l_boundary());
    std::vector<vector2> const bases{point(0.5, 0.5),   point(0.5, -0.5),  point(-0.5, -0.5),
                                     point(-0.5, -0.5), point(-0.5, -0.5), point(-0.5, 0.5)};
    add_first_bisectors(state, {5, 0, 1, 2, 3, 4});
    for (std::size_t node = 0; node < bases.size(); ++node)
    {
        skeleton_solver::detail::get_edge(state.graph, edge_id{6 + static_cast<int>(node)}).basis = bases[node];
    }
    link_ring(state, {6, 7, 8, 9, 10, 11});
    return state;
}

solver_state make_ringed_strip(hand_bisector instigator, vector2 from_basis)
{
    solver_state state = make_strip_state();
    add_hand_bisector(state, instigator);
    add_downward_ends(state, from_basis);
    link_ring(state, {strike_from_end.value, strike_to_end.value});
    return state;
}

solver_state make_strip_state()
{
    prepared_boundary strip = make_square_boundary();
    strip.vertices = {point(0, 0), point(0, 2), point(8, 2), point(8, 0)};
    return skeleton_solver::detail::make_solver_state(strip);
}

void add_downward_ends(solver_state& state, vector2 from_basis)
{
    add_hand_bisector(state, hand_bisector{.source = node_id{1},
                                           .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{0}},
                                           .basis = from_basis});
    add_hand_bisector(state, hand_bisector{.source = node_id{2},
                                           .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                           .widdershins_parent = widdershins_parent_id{edge_id{1}},
                                           .basis = point(0, -1)});
}
}
