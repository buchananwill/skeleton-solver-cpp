#include "graph_edits.h"
#include "layer_links.h"
#include "solve_stages_birth_states.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::solver_state;

void check_collapse_is_born_and_linked();
void check_collapse_ring_at_two_nodes_is_born();
void check_outgoing_order_and_numbering();

void add_births_rows()
{
    add_test("skeleton.solve_stages.births.collapse.is_born_and_linked", check_collapse_is_born_and_linked);
    add_test("skeleton.solve_stages.births.collapse.ring_at_one_node_is_never_born",
             [] { expect_ring_at_one_node_never_born({{0}, {1}}); });
    add_test("skeleton.solve_stages.births.collapse.ring_at_two_nodes_is_born",
             check_collapse_ring_at_two_nodes_is_born);
    add_test("skeleton.solve_stages.births.outgoing.members_partitions_collapses_in_order",
             check_outgoing_order_and_numbering);
}

// One birth between 7 and 4 on the ring, born as bisector 8: it takes the birth's links and the neighbours take it.
void check_collapse_is_born_and_linked()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{7}, clockwise_number{to_token_number(0)}, widdershins_number{6});
    set_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{to_token_number(0)});
    layer_links layer =
        make_layer({make_square_corner_birth(birth_corner_number{0}, clockwise_number{4}, widdershins_number{7})});
    expect_ring_births(state, layer, {{0}},
                       {.outgoing = outgoing_numbers{{4, 5, 6, 7, 8}}, .partitions = partition_numbers{}});
    expect_links(state, edge_id{8}, clockwise_number{4}, widdershins_number{7});
    expect_links(state, edge_id{7}, clockwise_number{8}, widdershins_number{6});
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{8});
    expect_layer_empty(layer);
}

// The same ring with its births at two nodes has extent and is born.
void check_collapse_ring_at_two_nodes_is_born()
{
    solver_state state = make_linked_square_state();
    layer_links layer = make_ringed_pair({.corner = birth_corner_number{0}, .source = birth_source_number{0}},
                                         {.corner = birth_corner_number{1}, .source = birth_source_number{1}});
    expect_ring_births(state, layer, {{0}, {1}},
                       {.outgoing = outgoing_numbers{{4, 5, 6, 7, 8, 9}}, .partitions = partition_numbers{}});
    expect_layer_empty(layer);
}

// The members still unaccepted in input order (5 is accepted), then the partition births, then the collapse births,
// whatever order the events came in, and an event of no birth bears none. The births 0 and 1 are one event, the 2 a
// collapse that comes first; 1 has the lesser arc, so it is born first as 8, and the collapse is born last as 10.
void check_outgoing_order_and_numbering()
{
    solver_state state = make_linked_square_state();
    skeleton_solver::detail::accept_edges(state, make_edge_ids({5}));
    layer_links layer =
        make_layer_beside_bisectors(state, {{.corner = birth_corner_number{0}, .member = beside_member_number{7}},
                                            {.corner = birth_corner_number{1}, .member = beside_member_number{6}},
                                            {.corner = birth_corner_number{3}, .member = beside_member_number{4}}});
    expect_ring_births(state, layer, {{2}, {}, {0, 1}},
                       {.outgoing = outgoing_numbers{{4, 6, 7, 8, 9, 10}}, .partitions = partition_numbers{{8, 9}}});
    EXPECT_EQ(read_clockwise_parent(state, edge_id{8}), 1);
    EXPECT_EQ(read_clockwise_parent(state, edge_id{9}), 0);
    EXPECT_EQ(read_clockwise_parent(state, edge_id{10}), 3);
}
}
