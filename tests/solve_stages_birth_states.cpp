#include "solve_stages_birth_states.h"

#include "edge_queries.h"
#include "layer_births.h"
#include "layer_links.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "step_failure.h"
#include "step_input.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_births;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_result;

void link_ring_of_two(solver_state& state, beside_member_number member, birth_token token);
void expect_births(layer_births const& births, expected_births const& expected);

hand_birth make_square_corner_birth(birth_corner_number corner, birth_source_number source, clockwise_number clockwise,
                                    widdershins_number widdershins)
{
    return hand_birth{
        .clockwise_parent = clockwise_parent_number{corner.value},
        .widdershins_parent =
            widdershins_parent_number{make_square_previous_walls()[static_cast<std::size_t>(corner.value)]},
        .clockwise = clockwise,
        .widdershins = widdershins,
        .source = source.value};
}

hand_birth make_square_corner_birth(birth_corner_number corner, clockwise_number clockwise,
                                    widdershins_number widdershins)
{
    return make_square_corner_birth(corner, birth_source_number{corner.value}, clockwise, widdershins);
}

layer_links make_ringed_pair(ringed_birth first, ringed_birth second)
{
    return make_layer({make_square_corner_birth(first.corner, first.source, clockwise_number{to_token_number(1)},
                                                widdershins_number{to_token_number(1)}),
                       make_square_corner_birth(second.corner, second.source, clockwise_number{to_token_number(0)},
                                                widdershins_number{to_token_number(0)})});
}

layer_links make_layer_beside_bisectors(solver_state& state, std::vector<beside_birth> const& births)
{
    std::vector<hand_birth> hand_births;
    for (std::size_t index = 0; index < births.size(); ++index)
    {
        beside_birth const& birth = births[index];
        link_ring_of_two(state, birth.member, birth_token{static_cast<int>(index)});
        hand_births.push_back(make_square_corner_birth(birth.corner, clockwise_number{birth.member.value},
                                                       widdershins_number{birth.member.value}));
    }
    return make_layer(hand_births);
}

layer_links make_repeat_layer(solver_state& state, ahead_member_number ahead, birth_source_number source)
{
    set_links(state, edge_id{4}, clockwise_number{to_token_number(0)}, widdershins_number{7});
    set_links(state, edge_id{ahead.value}, clockwise_number{ahead.value + 1}, widdershins_number{to_token_number(1)});
    return make_layer(
        {make_square_corner_birth(birth_corner_number{0}, clockwise_number{to_token_number(1)}, widdershins_number{4}),
         make_square_corner_birth(birth_corner_number{0}, source, clockwise_number{ahead.value},
                                  widdershins_number{to_token_number(0)})});
}

std::vector<std::vector<birth_token>> make_borne(token_lists const& borne)
{
    std::vector<std::vector<birth_token>> tokens;
    for (std::vector<int> const& event_births : borne)
    {
        std::ranges::transform(event_births, std::back_inserter(tokens.emplace_back()),
                               [](int number) { return birth_token{number}; });
    }
    return tokens;
}

step_result<layer_births> bear_ring_births(solver_state& state, layer_links& layer, token_lists const& borne)
{
    return skeleton_solver::detail::bear_births(state, layer, make_edge_ids({4, 5, 6, 7}), make_borne(borne));
}

void expect_ring_births(solver_state& state, layer_links& layer, token_lists const& borne,
                        expected_births const& expected)
{
    std::optional<layer_births> const births = expect_some(bear_ring_births(state, layer, borne));
    if (births.has_value())
    {
        expect_births(*births, expected);
    }
}

void expect_ring_at_one_node_never_born(token_lists const& borne)
{
    solver_state state = make_linked_square_state();
    std::size_t const edge_count = state.graph.edges.size();
    layer_links layer = make_ringed_pair({.corner = birth_corner_number{0}, .source = birth_source_number{0}},
                                         {.corner = birth_corner_number{1}, .source = birth_source_number{0}});
    expect_ring_births(state, layer, borne,
                       {.outgoing = outgoing_numbers{{4, 5, 6, 7}}, .partitions = partition_numbers{}});
    EXPECT_EQ(state.graph.edges.size(), edge_count);
    expect_layer_empty(layer);
}

int read_clockwise_parent(solver_state const& state, edge_id id)
{
    return skeleton_solver::detail::get_interior_edge(state.graph, id).clockwise_parent.value.value;
}

void expect_births(layer_births const& births, expected_births const& expected)
{
    EXPECT_EQ(list_ids(births.outgoing), expected.outgoing.value);
    EXPECT_EQ(list_ids(births.partitions.value), expected.partitions.value);
}

void link_ring_of_two(solver_state& state, beside_member_number member, birth_token token)
{
    set_links(state, edge_id{member.value}, clockwise_number{to_token_number(token.value)},
              widdershins_number{to_token_number(token.value)});
}

id_lists list_children(std::vector<step_input> const& children)
{
    return list_id_groups(children, [](step_input const& child) { return child.members; });
}
}
