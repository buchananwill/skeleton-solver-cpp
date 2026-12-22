#include "layer_links.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <map>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::solver_state;

void check_births_stand_where_the_cut_puts_them();
void check_ring_of_four_divides_into_two_rings();
void check_ring_of_two();

void add_layer_link_split_rows()
{
    add_test("skeleton.solve_stages.layer_links.split.births_stand_where_the_cut_puts_them",
             check_births_stand_where_the_cut_puts_them);
    add_test("skeleton.solve_stages.layer_links.split.ring_of_four_divides_into_two_rings",
             check_ring_of_four_divides_into_two_rings);
    add_test("skeleton.solve_stages.layer_links.split.ring_of_two", check_ring_of_two);
}

// 58: on the six ring bisector 5 strikes the segment of wall 3 from 8 to 9. The first birth stands from 8 to 5's
// clockwise neighbour 6, the second from 5's widdershins neighbour 4 to the piece's end 9, and the cut is recorded.
void check_births_stand_where_the_cut_puts_them()
{
    solver_state state = make_linked_six_ring_state();
    layer_links layer;
    split_and_expect_tokens(state, layer,
                            make_wall_three_strike(strike_instigator_number{5}, strike_from_number{8},
                                                   strike_to_number{9}, make_cut_position()));
    expect_birth_parents(layer, birth_token{0}, clockwise_parent_number{1}, widdershins_parent_number{3});
    expect_birth_parents(layer, birth_token{1}, clockwise_parent_number{3}, widdershins_parent_number{0});
    expect_birth_links(layer, birth_token{0}, clockwise_number{6}, widdershins_number{8});
    expect_birth_links(layer, birth_token{1}, clockwise_number{9}, widdershins_number{4});
    expect_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{8}, clockwise_number{to_token_number(0)}, widdershins_number{7});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(0)});
    expect_links(state, edge_id{4}, clockwise_number{to_token_number(1)}, widdershins_number{9});
    expect_links(state, edge_id{9}, clockwise_number{4}, widdershins_number{to_token_number(1)});
    expect_division(layer, birth_token{0},
                    skeleton_solver::detail::division{
                        .wall = exterior_id{3}, .position = make_cut_position(), .after = birth_token{1}});
    EXPECT_EQ(layer.divisions.size(), 1U);
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{5, 0}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{5, 1}}));
}

// Bisector 5 of the square's ring strikes the segment from 7 to 4: the ring divides into 7, the first birth and 6, and
// 4 and the second birth.
void check_ring_of_four_divides_into_two_rings()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    split_and_expect_tokens(state, layer,
                            make_wall_three_strike(strike_instigator_number{5}, strike_from_number{7},
                                                   strike_to_number{4}, make_cut_position()));
    expect_birth_links(layer, birth_token{0}, clockwise_number{6}, widdershins_number{7});
    expect_birth_links(layer, birth_token{1}, clockwise_number{4}, widdershins_number{4});
    expect_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{7}, clockwise_number{to_token_number(0)}, widdershins_number{6});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(0)});
    expect_links(state, edge_id{4}, clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(1)});
}

// The instigator retires before the births link, so on a ring of two the births overwrite each other's writes to 5 and
// the retired instigator keeps only the second birth's.
void check_ring_of_two()
{
    solver_state state = make_linked_square_state();
    link_ring(state, {4, 5});
    layer_links layer;
    split_and_expect_tokens(state, layer,
                            make_wall_three_strike(strike_instigator_number{4}, strike_from_number{5},
                                                   strike_to_number{4}, make_cut_position()));
    expect_birth_links(layer, birth_token{0}, clockwise_number{5}, widdershins_number{5});
    expect_birth_links(layer, birth_token{1}, clockwise_number{4}, widdershins_number{5});
    expect_links(state, edge_id{5}, clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(0)});
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{to_token_number(1)});
}
}
