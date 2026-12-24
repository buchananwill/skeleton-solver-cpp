#include "solve_stages_layer_link_states.h"

#include "bisection.h"
#include "collision_event.h"
#include "layer_links.h"
#include "merge_types.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::pending_birth;
using skeleton_solver::detail::solver_state;

skeleton_solver::detail::bisection make_hand_bisection(clockwise_parent_number clockwise_parent,
                                                       widdershins_parent_number widdershins_parent,
                                                       skeleton_solver::node_id source)
{
    return skeleton_solver::detail::bisection{
        .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{clockwise_parent.value}},
        .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{widdershins_parent.value}},
        .source = source};
}

skeleton_solver::detail::bisection make_hand_bisection(clockwise_parent_number clockwise_parent,
                                                       widdershins_parent_number widdershins_parent)
{
    return make_hand_bisection(clockwise_parent, widdershins_parent, skeleton_solver::node_id{0});
}

skeleton_solver::detail::bisection make_worked_bisection()
{
    return make_hand_bisection(clockwise_parent_number{1}, widdershins_parent_number{3});
}

layer_links make_layer(std::vector<hand_birth> const& births)
{
    layer_links layer;
    for (hand_birth const& birth : births)
    {
        layer.births.push_back(
            pending_birth{.born = make_hand_bisection(birth.clockwise_parent, birth.widdershins_parent,
                                                      skeleton_solver::node_id{birth.source}),
                          .links = make_wavefront_links(birth.clockwise, birth.widdershins),
                          .is_pending = true});
    }
    return layer;
}

void expect_birth_links(layer_links const& layer, birth_token birth, clockwise_number clockwise,
                        widdershins_number widdershins)
{
    ASSERT_LT(static_cast<std::size_t>(birth.value), layer.births.size()) << "birth " << birth.value;
    expect_link_numbers(layer.births[static_cast<std::size_t>(birth.value)].links, clockwise, widdershins,
                        "birth " + std::to_string(birth.value));
}

void expect_birth_parents(layer_links const& layer, birth_token birth, clockwise_parent_number clockwise_parent,
                          widdershins_parent_number widdershins_parent)
{
    ASSERT_LT(static_cast<std::size_t>(birth.value), layer.births.size()) << "birth " << birth.value;
    skeleton_solver::detail::bisection const& born = layer.births[static_cast<std::size_t>(birth.value)].born;
    EXPECT_EQ(born.clockwise_parent.value.value, clockwise_parent.value) << "clockwise parent of birth " << birth.value;
    EXPECT_EQ(born.widdershins_parent.value.value, widdershins_parent.value)
        << "widdershins parent of birth " << birth.value;
}

void expect_births(layer_links const& layer, std::vector<birth_token> const& born,
                   std::vector<hand_birth> const& expected)
{
    ASSERT_EQ(born.size(), expected.size());
    ASSERT_EQ(layer.births.size(), expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index)
    {
        EXPECT_EQ(born[index].value, static_cast<int>(index));
        expect_birth_parents(layer, born[index], expected[index].clockwise_parent, expected[index].widdershins_parent);
        expect_birth_links(layer, born[index], expected[index].clockwise, expected[index].widdershins);
        EXPECT_EQ(layer.births[index].born.source.value, expected[index].source) << "source of birth " << index;
    }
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

void expect_layer_empty(layer_links const& layer)
{
    EXPECT_TRUE(layer.births.empty());
    EXPECT_TRUE(layer.clockwise_successors.value.empty());
    EXPECT_TRUE(layer.widdershins_successors.value.empty());
    EXPECT_TRUE(layer.divisions.empty());
}

void add_hand_division(layer_links& layer, birth_token before, skeleton_solver::detail::division cut)
{
    layer.divisions.insert_or_assign(before.value, cut);
}

void expect_division(layer_links const& layer, birth_token before, skeleton_solver::detail::division expected)
{
    auto const found = layer.divisions.find(before.value);
    ASSERT_NE(found, layer.divisions.end()) << "no cut before birth " << before.value;
    EXPECT_EQ(found->second.wall.value, expected.wall.value);
    expect_same_vector(found->second.position, expected.position, "the cut position");
    EXPECT_EQ(found->second.after.value, expected.after.value);
}

void add_wall_three_cut(layer_links& layer, birth_token before)
{
    add_hand_division(layer, before,
                      skeleton_solver::detail::division{.wall = skeleton_solver::exterior_id{3},
                                                        .position = make_cut_position(),
                                                        .after = birth_token{before.value + 1}});
}

edge_id add_unlinked_bisector(solver_state& state)
{
    return add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
}

birth_token link_worked_gap_between(solver_state& state, layer_links& layer, gap_last_number last,
                                    gap_first_number first)
{
    return skeleton_solver::detail::link_merge_gap(
        state, layer, make_hand_merge_gap(last, first, clockwise_parent_number{2}, widdershins_parent_number{0}),
        make_worked_bisection());
}

birth_token link_worked_gap(solver_state& state, layer_links& layer)
{
    return link_worked_gap_between(state, layer, gap_last_number{5}, gap_first_number{4});
}

skeleton_solver::detail::wavefront_segment make_wall_three_segment(strike_from_number from, strike_to_number to)
{
    return skeleton_solver::detail::wavefront_segment{.wall = skeleton_solver::exterior_id{3},
                                                      .from =
                                                          skeleton_solver::detail::segment_from_id{edge_id{from.value}},
                                                      .to = skeleton_solver::detail::segment_to_id{edge_id{to.value}}};
}

skeleton_solver::detail::split_strike make_wall_three_strike(strike_instigator_number instigator,
                                                             strike_from_number from, strike_to_number to,
                                                             skeleton_solver::vector2 position)
{
    return skeleton_solver::detail::split_strike{.instigator =
                                                     skeleton_solver::detail::instigator_id{edge_id{instigator.value}},
                                                 .segment = make_wall_three_segment(from, to),
                                                 .position = position};
}

void split_and_expect_tokens(solver_state& state, layer_links& layer, skeleton_solver::detail::split_strike strike)
{
    std::size_t const first = layer.births.size();
    expect_cut_tokens(skeleton_solver::detail::link_split(state, layer, strike, make_wall_three_cut_bisections()),
                      first);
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
    add_unlinked_bisector(state);
    add_unlinked_bisector(state);
    link_ring(state, {4, 5, 6, 7, 8, 9});
    return state;
}

void add_lone_ring(solver_state& state)
{
    add_unlinked_bisector(state);
    add_unlinked_bisector(state);
    link_ring(state, {10, 11});
}

solver_state make_cut_six_ring_state()
{
    solver_state state = make_linked_six_ring_state();
    set_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
    set_links(state, edge_id{8}, clockwise_number{to_token_number(0)}, widdershins_number{7});
    set_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(0)});
    set_links(state, edge_id{4}, clockwise_number{to_token_number(1)}, widdershins_number{9});
    set_links(state, edge_id{9}, clockwise_number{4}, widdershins_number{to_token_number(1)});
    return state;
}

layer_links make_cut_layer(clockwise_number first_clockwise, widdershins_number second_widdershins)
{
    layer_links layer = make_layer({{.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = first_clockwise,
                                     .widdershins = widdershins_number{8}},
                                    {.clockwise_parent = clockwise_parent_number{3},
                                     .widdershins_parent = widdershins_parent_number{0},
                                     .clockwise = clockwise_number{9},
                                     .widdershins = second_widdershins}});
    add_wall_three_cut(layer, birth_token{0});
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

skeleton_solver::detail::merge_gap make_hand_merge_gap(gap_last_number last, gap_first_number first,
                                                       clockwise_parent_number clockwise_wall,
                                                       widdershins_parent_number widdershins_wall)
{
    return skeleton_solver::detail::merge_gap{
        .last_arrival = skeleton_solver::detail::last_arrival_id{edge_id{last.value}},
        .first_departure = skeleton_solver::detail::first_departure_id{edge_id{first.value}},
        .clockwise_wall = skeleton_solver::clockwise_parent_id{edge_id{clockwise_wall.value}},
        .widdershins_wall = skeleton_solver::widdershins_parent_id{edge_id{widdershins_wall.value}}};
}

std::array<skeleton_solver::detail::bisection, 2> make_wall_three_cut_bisections()
{
    return {make_hand_bisection(clockwise_parent_number{1}, widdershins_parent_number{3}),
            make_hand_bisection(clockwise_parent_number{3}, widdershins_parent_number{0})};
}

void expect_cut_tokens(std::array<birth_token, 2> tokens, std::size_t first)
{
    EXPECT_EQ(static_cast<std::size_t>(tokens[0].value), first);
    EXPECT_EQ(static_cast<std::size_t>(tokens[1].value), first + 1);
}
}
