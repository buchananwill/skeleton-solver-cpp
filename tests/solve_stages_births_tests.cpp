#include "graph_edits.h"
#include "layer_births.h"
#include "layer_links.h"
#include "solve_stages_birth_states.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

void check_collapse_is_born_and_linked();
void check_collapse_ring_at_one_node_is_never_born();
void check_collapse_ring_at_two_nodes_is_born();
void check_partition_ring_at_one_node_is_never_born();
void check_outgoing_order_and_numbering();
void check_accepted_parent_partway();

void add_births_rows()
{
    add_test("skeleton.solve_stages.births.collapse.is_born_and_linked", check_collapse_is_born_and_linked);
    add_test("skeleton.solve_stages.births.collapse.ring_at_one_node_is_never_born",
             check_collapse_ring_at_one_node_is_never_born);
    add_test("skeleton.solve_stages.births.collapse.ring_at_two_nodes_is_born",
             check_collapse_ring_at_two_nodes_is_born);
    add_test("skeleton.solve_stages.births.partition.ring_at_one_node_is_never_born",
             check_partition_ring_at_one_node_is_never_born);
    add_test("skeleton.solve_stages.births.outgoing.members_partitions_collapses_in_order",
             check_outgoing_order_and_numbering);
    add_test("skeleton.solve_stages.births.failure.accepted_parent_partway", check_accepted_parent_partway);
}

// One birth between 7 and 4 on the ring, born as bisector 8: it takes the birth's links and the neighbours take it.
void check_collapse_is_born_and_linked()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{7}, clockwise_number{to_token_number(0)}, widdershins_number{6});
    set_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{to_token_number(0)});
    layer_links layer =
        make_layer({make_square_corner_birth(birth_corner_number{0}, clockwise_number{4}, widdershins_number{7})});
    expect_births(bear_listed_births(state, layer, {4, 5, 6, 7}, {{0}}), {4, 5, 6, 7, 8}, {});
    expect_links(state, edge_id{8}, clockwise_number{4}, widdershins_number{7});
    expect_links(state, edge_id{7}, clockwise_number{8}, widdershins_number{6});
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{8});
    expect_layer_empty(layer);
}

// 68: two births with each other's links, both sourced at node 0, are the residue of a closed face and are not born.
void check_collapse_ring_at_one_node_is_never_born()
{
    solver_state state = make_linked_square_state();
    std::size_t const edge_count = state.graph.edges.size();
    layer_links layer = make_layer(
        {make_square_corner_birth(birth_corner_number{0}, birth_source_number{0}, clockwise_number{to_token_number(1)},
                                  widdershins_number{to_token_number(1)}),
         make_square_corner_birth(birth_corner_number{1}, birth_source_number{0}, clockwise_number{to_token_number(0)},
                                  widdershins_number{to_token_number(0)})});
    expect_births(bear_listed_births(state, layer, {4, 5, 6, 7}, {{0}, {1}}), {4, 5, 6, 7}, {});
    EXPECT_EQ(state.graph.edges.size(), edge_count);
    expect_layer_empty(layer);
}

// The same ring with its births at two nodes has extent and is born.
void check_collapse_ring_at_two_nodes_is_born()
{
    solver_state state = make_linked_square_state();
    layer_links layer =
        make_layer({make_square_corner_birth(birth_corner_number{0}, clockwise_number{to_token_number(1)},
                                             widdershins_number{to_token_number(1)}),
                    make_square_corner_birth(birth_corner_number{1}, clockwise_number{to_token_number(0)},
                                             widdershins_number{to_token_number(0)})});
    expect_births(bear_listed_births(state, layer, {4, 5, 6, 7}, {{0}, {1}}), {4, 5, 6, 7, 8, 9}, {});
    expect_layer_empty(layer);
}

// An event of two births partitions, and its births in a ring at one node are no more born than a collapse's.
void check_partition_ring_at_one_node_is_never_born()
{
    solver_state state = make_linked_square_state();
    std::size_t const edge_count = state.graph.edges.size();
    layer_links layer = make_layer(
        {make_square_corner_birth(birth_corner_number{0}, birth_source_number{0}, clockwise_number{to_token_number(1)},
                                  widdershins_number{to_token_number(1)}),
         make_square_corner_birth(birth_corner_number{1}, birth_source_number{0}, clockwise_number{to_token_number(0)},
                                  widdershins_number{to_token_number(0)})});
    expect_births(bear_listed_births(state, layer, {4, 5, 6, 7}, {{0, 1}}), {4, 5, 6, 7}, {});
    EXPECT_EQ(state.graph.edges.size(), edge_count);
}

// The members still unaccepted in input order (5 is accepted), then the partition births, then the collapse births,
// whatever order the events came in, and an event of no birth bears none. The births 0 and 1 are one event, the 2 a
// collapse that comes first; 1 has the lesser arc, so it is born first as 8, and the collapse is born last as 10.
void check_outgoing_order_and_numbering()
{
    solver_state state = make_linked_square_state();
    skeleton_solver::detail::accept_edges(state, make_edge_ids({5}));
    link_ring_of_two(state, beside_member_number{7}, 0);
    link_ring_of_two(state, beside_member_number{6}, 1);
    link_ring_of_two(state, beside_member_number{4}, 2);
    layer_links layer = make_layer({make_birth_beside_bisector(birth_corner_number{0}, beside_member_number{7}),
                                    make_birth_beside_bisector(birth_corner_number{1}, beside_member_number{6}),
                                    make_birth_beside_bisector(birth_corner_number{3}, beside_member_number{4})});
    expect_births(bear_listed_births(state, layer, {4, 5, 6, 7}, {{2}, {}, {0, 1}}), {4, 6, 7, 8, 9, 10}, {8, 9});
    EXPECT_EQ(read_clockwise_parent(state, edge_id{8}), 1);
    EXPECT_EQ(read_clockwise_parent(state, edge_id{9}), 0);
    EXPECT_EQ(read_clockwise_parent(state, edge_id{10}), 3);
}

// No birth is filtered for its parents: the second collapse has the accepted wall 0 as its widdershins parent, so the
// call fails with the first born and the layer not settled.
void check_accepted_parent_partway()
{
    solver_state state = make_linked_square_state();
    skeleton_solver::detail::accept_edges(state, make_edge_ids({0}));
    std::size_t const edge_count = state.graph.edges.size();
    layer_links layer =
        make_layer({make_square_corner_birth(birth_corner_number{2}, clockwise_number{to_token_number(1)},
                                             widdershins_number{to_token_number(1)}),
                    make_square_corner_birth(birth_corner_number{1}, clockwise_number{to_token_number(0)},
                                             widdershins_number{to_token_number(0)})});
    std::vector<std::vector<birth_token>> const borne{{birth_token{0}}, {birth_token{1}}};
    expect_failure(skeleton_solver::detail::bear_births(state, layer, make_edge_ids({4, 5, 6, 7}), borne),
                   step_failure_kind::accepted_parent);
    EXPECT_EQ(state.graph.edges.size(), edge_count + 1);
}
}
