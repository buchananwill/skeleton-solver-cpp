#include "solve_stages_layer_link_states.h"

#include "bisection.h"
#include "collision_event.h"
#include "layer_links.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <map>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::pending_birth;
using skeleton_solver::detail::solver_state;

int token_number(int index)
{
    return -2 - index;
}

skeleton_solver::detail::bisection make_hand_bisection(clockwise_parent_number clockwise_parent,
                                                       widdershins_parent_number widdershins_parent)
{
    return skeleton_solver::detail::bisection{
        .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{clockwise_parent.value}},
        .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{widdershins_parent.value}},
        .source = skeleton_solver::node_id{0}};
}

layer_links make_layer(std::vector<hand_birth> const& births)
{
    layer_links layer;
    for (hand_birth const& birth : births)
    {
        skeleton_solver::detail::bisection born = make_hand_bisection(birth.clockwise_parent, birth.widdershins_parent);
        born.source = skeleton_solver::node_id{birth.source};
        layer.births.push_back(pending_birth{
            .born = born,
            .links =
                skeleton_solver::detail::wavefront_links{
                    .clockwise = skeleton_solver::detail::clockwise_link{make_link(birth.clockwise.value)},
                    .widdershins = skeleton_solver::detail::widdershins_link{make_link(birth.widdershins.value)}},
            .is_pending = true});
    }
    return layer;
}

void expect_birth_links(layer_links const& layer, birth_index birth, clockwise_number clockwise,
                        widdershins_number widdershins)
{
    ASSERT_LT(static_cast<std::size_t>(birth.value), layer.births.size()) << "birth " << birth.value;
    pending_birth const& held = layer.births[static_cast<std::size_t>(birth.value)];
    EXPECT_EQ(number_link(held.links.clockwise.value), clockwise.value) << "clockwise link of birth " << birth.value;
    EXPECT_EQ(number_link(held.links.widdershins.value), widdershins.value)
        << "widdershins link of birth " << birth.value;
}

void expect_birth_parents(layer_links const& layer, birth_index birth, clockwise_parent_number clockwise_parent,
                          widdershins_parent_number widdershins_parent)
{
    ASSERT_LT(static_cast<std::size_t>(birth.value), layer.births.size()) << "birth " << birth.value;
    skeleton_solver::detail::bisection const& born = layer.births[static_cast<std::size_t>(birth.value)].born;
    EXPECT_EQ(born.clockwise_parent.value.value, clockwise_parent.value) << "clockwise parent of birth " << birth.value;
    EXPECT_EQ(born.widdershins_parent.value.value, widdershins_parent.value)
        << "widdershins parent of birth " << birth.value;
}

std::map<int, int> list_successors(std::map<int, birth_token> const& successors)
{
    std::map<int, int> listed;
    for (auto const& [retired, token] : successors)
    {
        listed.insert_or_assign(retired, token.value);
    }
    return listed;
}

void add_hand_division(layer_links& layer, birth_index before, hand_division cut)
{
    layer.divisions.insert_or_assign(
        before.value, skeleton_solver::detail::division{
                          .wall = cut.wall, .position = cut.position, .after = birth_token{cut.after.value}});
}

void expect_division(layer_links const& layer, birth_index before, hand_division expected)
{
    auto const found = layer.divisions.find(before.value);
    ASSERT_NE(found, layer.divisions.end()) << "no cut before birth " << before.value;
    EXPECT_EQ(found->second.wall.value, expected.wall.value);
    expect_same_vector(found->second.position, expected.position, "the cut position");
    EXPECT_EQ(found->second.after.value, expected.after.value);
}

skeleton_solver::detail::split_strike make_wall_three_strike(strike_instigator_number instigator,
                                                             strike_from_number from, strike_to_number to,
                                                             skeleton_solver::vector2 position)
{
    return skeleton_solver::detail::split_strike{
        .instigator = skeleton_solver::detail::instigator_id{edge_id{instigator.value}},
        .segment =
            skeleton_solver::detail::wavefront_segment{
                .wall = skeleton_solver::exterior_id{3},
                .from = skeleton_solver::detail::segment_from_id{edge_id{from.value}},
                .to = skeleton_solver::detail::segment_to_id{edge_id{to.value}}},
        .position = position};
}

skeleton_solver::vector2 make_cut_position()
{
    return point(1.0, 0.0);
}

skeleton_solver::vector2 make_position_behind_cut()
{
    return point(1.5, 0.0);
}

skeleton_solver::vector2 make_position_past_cut()
{
    return point(0.5, 0.0);
}

solver_state make_linked_six_ring_state()
{
    solver_state state = make_linked_square_state();
    add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
    add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
    link_ring(state, {4, 5, 6, 7, 8, 9});
    return state;
}

void add_lone_ring(solver_state& state)
{
    add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
    add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
    link_ring(state, {10, 11});
}

solver_state make_cut_six_ring_state()
{
    solver_state state = make_linked_six_ring_state();
    set_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
    set_links(state, edge_id{8}, clockwise_number{token_number(0)}, widdershins_number{7});
    set_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{token_number(0)});
    set_links(state, edge_id{4}, clockwise_number{token_number(1)}, widdershins_number{9});
    set_links(state, edge_id{9}, clockwise_number{4}, widdershins_number{token_number(1)});
    return state;
}

layer_links make_cut_layer()
{
    layer_links layer = make_layer({{.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{6},
                                     .widdershins = widdershins_number{8}},
                                    {.clockwise_parent = clockwise_parent_number{3},
                                     .widdershins_parent = widdershins_parent_number{0},
                                     .clockwise = clockwise_number{9},
                                     .widdershins = widdershins_number{4}}});
    add_hand_division(layer, birth_index{0},
                      hand_division{.wall = skeleton_solver::exterior_id{3},
                                    .position = make_cut_position(),
                                    .after = birth_index{1}});
    layer.clockwise_successors.value.insert_or_assign(5, birth_token{0});
    layer.widdershins_successors.value.insert_or_assign(5, birth_token{1});
    return layer;
}

void expect_square_ring_unchanged(solver_state const& state)
{
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{7});
    expect_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{4});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{5});
    expect_links(state, edge_id{7}, clockwise_number{4}, widdershins_number{6});
}
}
