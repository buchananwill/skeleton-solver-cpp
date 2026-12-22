#include "layer_links.h"
#include "solve_stages_birth_states.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <cstddef>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::solver_state;

void check_partitions_are_ordered_by_arc();
void check_partitions_of_equal_arc_are_ordered_by_clockwise_parent();
void check_repeat_goes_where_the_links_meet();
void check_repeat_stays_where_the_links_do_not_meet();
void check_repeat_of_another_node_stays();

void add_births_partition_rows()
{
    add_test("skeleton.solve_stages.births.partition.order.arc_before_clockwise_parent",
             check_partitions_are_ordered_by_arc);
    add_test("skeleton.solve_stages.births.partition.order.equal_arcs_by_clockwise_parent",
             check_partitions_of_equal_arc_are_ordered_by_clockwise_parent);
    add_test("skeleton.solve_stages.births.partition.repeat.goes_where_the_links_meet",
             check_repeat_goes_where_the_links_meet);
    add_test("skeleton.solve_stages.births.partition.repeat.stays_where_the_links_do_not_meet",
             check_repeat_stays_where_the_links_do_not_meet);
    add_test("skeleton.solve_stages.births.partition.repeat.of_another_node_stays", check_repeat_of_another_node_stays);
}

// Each birth has a ring of two with one bisector, so its arc is the clockwise steps from its parent to the bisector's:
// 0 to 7 is 3, and 1 to 5 is 0. Given 0 then 1 the births are born 1 first, as 8, though 0 has the lesser parent.
void check_partitions_are_ordered_by_arc()
{
    solver_state state = make_linked_square_state();
    link_ring_of_two(state, beside_member_number{7}, 0);
    link_ring_of_two(state, beside_member_number{5}, 1);
    layer_links layer = make_layer({make_birth_beside_bisector(birth_corner_number{0}, beside_member_number{7}),
                                    make_birth_beside_bisector(birth_corner_number{1}, beside_member_number{5})});
    expect_births(bear_listed_births(state, layer, {4, 5, 6, 7}, {{0, 1}}), {4, 5, 6, 7, 8, 9}, {8, 9});
    EXPECT_EQ(read_clockwise_parent(state, edge_id{8}), 1);
    EXPECT_EQ(read_clockwise_parent(state, edge_id{9}), 0);
}

// The arcs are both 0, 2 to 6 and 1 to 5, so the births are born by their clockwise parents, 1 then 2.
void check_partitions_of_equal_arc_are_ordered_by_clockwise_parent()
{
    solver_state state = make_linked_square_state();
    link_ring_of_two(state, beside_member_number{6}, 0);
    link_ring_of_two(state, beside_member_number{5}, 1);
    layer_links layer = make_layer({make_birth_beside_bisector(birth_corner_number{2}, beside_member_number{6}),
                                    make_birth_beside_bisector(birth_corner_number{1}, beside_member_number{5})});
    expect_births(bear_listed_births(state, layer, {4, 5, 6, 7}, {{0, 1}}), {4, 5, 6, 7, 8, 9}, {8, 9});
    EXPECT_EQ(read_clockwise_parent(state, edge_id{8}), 1);
    EXPECT_EQ(read_clockwise_parent(state, edge_id{9}), 2);
}

// The births 0 and 1 stand in that order between 4 and 5, with one start and one source: 1 repeats 0. Its neighbours,
// the birth 0 whose clockwise parent is 0 and 5 whose widdershins parent is 0, have parents that meet, so 1 goes unborn
// and the layer is settled round it.
void check_repeat_goes_where_the_links_meet()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{to_token_number(0)}, widdershins_number{7});
    set_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{to_token_number(1)});
    layer_links layer = make_layer(
        {make_square_corner_birth(birth_corner_number{0}, clockwise_number{to_token_number(1)}, widdershins_number{4}),
         make_square_corner_birth(birth_corner_number{0}, clockwise_number{5},
                                  widdershins_number{to_token_number(0)})});
    std::size_t const edge_count = state.graph.edges.size();
    expect_births(bear_listed_births(state, layer, {4, 5, 6, 7}, {{0, 1}}), {4, 5, 6, 7, 8}, {8});
    EXPECT_EQ(state.graph.edges.size(), edge_count + 1);
    expect_links(state, edge_id{4}, clockwise_number{8}, widdershins_number{7});
    expect_links(state, edge_id{8}, clockwise_number{5}, widdershins_number{4});
    expect_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{8});
}

// Where the second stands before 6, whose widdershins parent is 1, the parents do not meet and both are born.
void check_repeat_stays_where_the_links_do_not_meet()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{to_token_number(0)}, widdershins_number{7});
    set_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(1)});
    layer_links layer = make_layer(
        {make_square_corner_birth(birth_corner_number{0}, clockwise_number{to_token_number(1)}, widdershins_number{4}),
         make_square_corner_birth(birth_corner_number{0}, clockwise_number{6},
                                  widdershins_number{to_token_number(0)})});
    expect_births(bear_listed_births(state, layer, {4, 5, 6, 7}, {{0, 1}}), {4, 5, 6, 7, 8, 9}, {8, 9});
}

// The same links as the first, but the second is sourced at node 1: a split at another point, which stays.
void check_repeat_of_another_node_stays()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{to_token_number(0)}, widdershins_number{7});
    set_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{to_token_number(1)});
    layer_links layer = make_layer(
        {make_square_corner_birth(birth_corner_number{0}, clockwise_number{to_token_number(1)}, widdershins_number{4}),
         make_square_corner_birth(birth_corner_number{0}, birth_source_number{1}, clockwise_number{5},
                                  widdershins_number{to_token_number(0)})});
    expect_births(bear_listed_births(state, layer, {4, 5, 6, 7}, {{0, 1}}), {4, 5, 6, 7, 8, 9}, {8, 9});
}
}
