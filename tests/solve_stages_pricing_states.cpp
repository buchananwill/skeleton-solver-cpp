#include "solve_stages_pricing_states.h"

#include "boundary.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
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
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;

[[nodiscard]] hand_bisector make_hand_bisector(node_id source, clockwise_parent_id clockwise,
                                               widdershins_parent_id widdershins, vector2 basis);
[[nodiscard]] solver_state make_square_pair_state(hand_bisector instigator, hand_bisector target);

solver_state make_corner_pair_state(vector2 instigator_basis, vector2 target_basis)
{
    return make_square_pair_state(make_hand_bisector(node_id{0}, clockwise_parent_id{edge_id{0}},
                                                     widdershins_parent_id{edge_id{3}}, instigator_basis),
                                  make_hand_bisector(node_id{1}, clockwise_parent_id{edge_id{1}},
                                                     widdershins_parent_id{edge_id{0}}, target_basis));
}

solver_state make_negative_pair_state()
{
    return make_square_pair_state(make_hand_bisector(node_id{0}, clockwise_parent_id{edge_id{0}},
                                                     widdershins_parent_id{edge_id{3}}, point(-0.5, 0.5)),
                                  make_hand_bisector(node_id{1}, clockwise_parent_id{edge_id{3}},
                                                     widdershins_parent_id{edge_id{0}}, point(-0.5, -0.5)));
}

solver_state make_collinear_state()
{
    return make_square_pair_state(make_hand_bisector(node_id{0}, clockwise_parent_id{edge_id{0}},
                                                     widdershins_parent_id{edge_id{3}}, point(0.5, 0.5)),
                                  make_hand_bisector(node_id{2}, clockwise_parent_id{edge_id{2}},
                                                     widdershins_parent_id{edge_id{1}}, point(0.5, 0.5)));
}

solver_state make_head_on_state()
{
    solver_state state = make_square_state_with_bisectors(0);
    add_hand_bisector(state, make_hand_bisector(node_id{1}, clockwise_parent_id{edge_id{0}},
                                                widdershins_parent_id{edge_id{3}}, point(1, 0)));
    add_hand_bisector(state,
                      make_hand_bisector(add_hand_node(state.graph, point(4, 2)), clockwise_parent_id{edge_id{2}},
                                         widdershins_parent_id{edge_id{1}}, point(-1, 0)));
    return state;
}

solver_state make_cancelling_state()
{
    return make_square_pair_state(
        make_hand_bisector(node_id{1}, clockwise_parent_id{edge_id{0}}, widdershins_parent_id{edge_id{3}}, point(1, 0)),
        make_hand_bisector(node_id{2}, clockwise_parent_id{edge_id{0}}, widdershins_parent_id{edge_id{3}},
                           point(-1, 0)));
}

solver_state make_zero_rate_state()
{
    return make_square_pair_state(make_hand_bisector(node_id{0}, clockwise_parent_id{edge_id{0}},
                                                     widdershins_parent_id{edge_id{3}}, point(0, 0.5)),
                                  make_hand_bisector(node_id{2}, clockwise_parent_id{edge_id{1}},
                                                     widdershins_parent_id{edge_id{0}}, point(-0.5, 0)));
}

solver_state make_double_strike_state()
{
    prepared_boundary strip = make_square_boundary();
    strip.vertices = {point(0, 0), point(0, 2), point(8, 2), point(8, 0)};
    solver_state state = skeleton_solver::detail::make_solver_state(strip);
    add_hand_bisector(state, make_hand_bisector(node_id{0}, clockwise_parent_id{edge_id{3}},
                                                widdershins_parent_id{edge_id{0}}, point(0.5, 0.5)));
    add_hand_bisector(state, make_hand_bisector(node_id{1}, clockwise_parent_id{edge_id{1}},
                                                widdershins_parent_id{edge_id{0}}, point(0, -1)));
    add_hand_bisector(state, make_hand_bisector(node_id{2}, clockwise_parent_id{edge_id{2}},
                                                widdershins_parent_id{edge_id{1}}, point(-0.5, 0.5)));
    add_hand_bisector(state, make_hand_bisector(node_id{3}, clockwise_parent_id{edge_id{3}},
                                                widdershins_parent_id{edge_id{2}}, point(-0.5, -0.5)));
    link_ring(state, {5, 6, 7});
    return state;
}

solver_state make_broken_double_strike_state()
{
    solver_state state = make_double_strike_state();
    set_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{7});
    return state;
}

hand_bisector make_hand_bisector(node_id source, clockwise_parent_id clockwise, widdershins_parent_id widdershins,
                                 vector2 basis)
{
    return hand_bisector{
        .source = source, .clockwise_parent = clockwise, .widdershins_parent = widdershins, .basis = basis};
}

solver_state make_square_pair_state(hand_bisector instigator, hand_bisector target)
{
    solver_state state = make_square_state_with_bisectors(0);
    add_hand_bisector(state, instigator);
    add_hand_bisector(state, target);
    return state;
}
}
