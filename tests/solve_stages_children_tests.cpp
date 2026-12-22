#include "layer_births.h"
#include "layer_children.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_input.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::child_group;
using skeleton_solver::detail::layer_births;
using skeleton_solver::detail::partition_birth_ids;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;

using id_lists = std::vector<std::vector<int>>;

// Groups of ids, the outgoing list and the partition births, with the children that should result as lists of members.
struct child_row
{
    std::string name;
    id_lists groups;
    std::vector<int> outgoing;
    std::vector<int> partitions;
    id_lists expected;
};

void check_child_order(child_row const& row);
void check_one_child_where_no_partition_was_born();
void check_children_are_the_rings_ordered_by_claim();
void check_children_list_members_in_outgoing_order();

[[nodiscard]] id_lists list_children(std::vector<step_input> const& children);

void add_children_rows()
{
    std::vector<child_row> const rows{{.name = "members_in_outgoing_order",
                                       .groups = {{9, 7, 8}},
                                       .outgoing = {7, 8, 9},
                                       .partitions = {},
                                       .expected = {{7, 8, 9}}},
                                      {.name = "claim_before_place",
                                       .groups = {{4, 5}, {8}, {9}},
                                       .outgoing = {4, 5, 8, 9},
                                       .partitions = {9, 8},
                                       .expected = {{9}, {8}, {4, 5}}},
                                      {.name = "no_claim_by_first_member_place",
                                       .groups = {{6, 7}, {4, 5}},
                                       .outgoing = {4, 5, 6, 7},
                                       .partitions = {},
                                       .expected = {{4, 5}, {6, 7}}},
                                      {.name = "earliest_partition_among_members",
                                       .groups = {{10}, {8, 9}},
                                       .outgoing = {8, 9, 10},
                                       .partitions = {9, 8, 10},
                                       .expected = {{8, 9}, {10}}},
                                      {.name = "partition_missing_from_outgoing_is_ignored",
                                       .groups = {{4}, {8}},
                                       .outgoing = {4, 8},
                                       .partitions = {20, 8},
                                       .expected = {{8}, {4}}},
                                      {.name = "member_missing_from_outgoing_keeps_its_place",
                                       .groups = {{5, 4}},
                                       .outgoing = {4},
                                       .partitions = {},
                                       .expected = {{5, 4}}}};
    for (child_row const& row : rows)
    {
        add_test("skeleton.solve_stages.births.children.order." + row.name, [row] { check_child_order(row); });
    }
    add_test("skeleton.solve_stages.births.children.one_ring.no_partition_is_one_child",
             check_one_child_where_no_partition_was_born);
    add_test("skeleton.solve_stages.births.children.one_ring.rings_ordered_by_claim",
             check_children_are_the_rings_ordered_by_claim);
    add_test("skeleton.solve_stages.births.children.one_ring.members_in_outgoing_order",
             check_children_list_members_in_outgoing_order);
}

id_lists list_children(std::vector<step_input> const& children)
{
    id_lists listed;
    std::ranges::transform(children, std::back_inserter(listed),
                           [](step_input const& child) { return list_ids(child.members); });
    return listed;
}

void check_child_order(child_row const& row)
{
    std::vector<child_group> groups;
    std::ranges::transform(row.groups, std::back_inserter(groups),
                           [](std::vector<int> const& group) { return child_group{make_edge_ids(group)}; });
    EXPECT_EQ(list_children(skeleton_solver::detail::order_child_steps(
                  groups, make_edge_ids(row.outgoing), partition_birth_ids{make_edge_ids(row.partitions)})),
              row.expected);
}

// With no partition birth the outgoing bisectors are one child whatever rings they make: 6, 7 and 4, 5 are two rings.
void check_one_child_where_no_partition_was_born()
{
    solver_state state = make_unlinked_square_state();
    link_ring(state, {4, 5});
    link_ring(state, {6, 7});
    layer_births const births{.outgoing = make_edge_ids({6, 7, 4, 5}), .partitions = partition_birth_ids{}};
    EXPECT_EQ(list_children(skeleton_solver::detail::find_children_of_one_ring(state, births)),
              (id_lists{{6, 7, 4, 5}}));
}

// Where a partition was born each ring is a child, and the ring holding it comes first though 4, 5 is found first.
void check_children_are_the_rings_ordered_by_claim()
{
    solver_state state = make_unlinked_square_state();
    link_ring(state, {4, 5});
    link_ring(state, {6, 7});
    layer_births const births{.outgoing = make_edge_ids({4, 5, 6, 7}),
                              .partitions = partition_birth_ids{make_edge_ids({6})}};
    EXPECT_EQ(list_children(skeleton_solver::detail::find_children_of_one_ring(state, births)),
              (id_lists{{6, 7}, {4, 5}}));
}

// One ring runs 6, 7, 4, 5 from 6, and its child lists the members in the order of the outgoing bisectors.
void check_children_list_members_in_outgoing_order()
{
    solver_state const state = make_linked_square_state();
    layer_births const births{.outgoing = make_edge_ids({6, 4, 7, 5}),
                              .partitions = partition_birth_ids{make_edge_ids({7})}};
    EXPECT_EQ(list_children(skeleton_solver::detail::find_children_of_one_ring(state, births)),
              (id_lists{{6, 4, 7, 5}}));
}
}
