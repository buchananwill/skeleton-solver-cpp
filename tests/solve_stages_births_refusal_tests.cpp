#include "exterior_graph.h"
#include "graph_edits.h"
#include "layer_links.h"
#include "solve_stages_birth_states.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::loop_index;
using skeleton_solver::detail::from_wall_id;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::to_wall_id;

// Two births ringed on each other, at nodes 0 and 1, whose parents are the walls the row gives, and the events that
// bore them; the failure that bearing them must give, as nothing of the layer is borne.
struct birth_refusal_row
{
    std::string name;
    token_lists borne;
    clockwise_parent_number clockwise_parent;
    widdershins_parent_number widdershins_parent;
};

// The steps from one wall to another, and the answer: nothing where either lies in no loop.
struct wall_steps_row
{
    std::string name;
    int from;
    int to;
    std::optional<int> expected;
};

void check_collapse_accepted_parent_partway();
void check_partition_accepted_parent_partway();
void check_births_are_refused(birth_refusal_row const& row);
void check_loop_of_a_wall_in_no_loop_is_absent();
void check_steps_between_walls(wall_steps_row const& row);
void check_unchecked_steps_count_a_wall_in_no_loop_as_one();

[[nodiscard]] layer_links make_pair_on_parents(clockwise_parent_number clockwise_parent,
                                               widdershins_parent_number widdershins_parent);

void add_births_refusal_rows()
{
    add_test("skeleton.solve_stages.births.failure.accepted_parent_partway", check_collapse_accepted_parent_partway);
    add_test("skeleton.solve_stages.births.failure.accepted_parent_partway_in_a_partition",
             check_partition_accepted_parent_partway);
    std::vector<birth_refusal_row> const refusals{{.name = "collapse_parents_past_every_loop",
                                                   .borne = {{0}, {1}},
                                                   .clockwise_parent = clockwise_parent_number{5},
                                                   .widdershins_parent = widdershins_parent_number{6}},
                                                  {.name = "collapse_widdershins_parent_past_every_loop",
                                                   .borne = {{0}, {1}},
                                                   .clockwise_parent = clockwise_parent_number{0},
                                                   .widdershins_parent = widdershins_parent_number{4}},
                                                  {.name = "collapse_clockwise_parent_negative",
                                                   .borne = {{0}, {1}},
                                                   .clockwise_parent = clockwise_parent_number{-1},
                                                   .widdershins_parent = widdershins_parent_number{3}},
                                                  {.name = "partition_parents_past_every_loop",
                                                   .borne = {{0, 1}},
                                                   .clockwise_parent = clockwise_parent_number{5},
                                                   .widdershins_parent = widdershins_parent_number{6}},
                                                  {.name = "collapse_token_past_the_births",
                                                   .borne = {{0}, {2}},
                                                   .clockwise_parent = clockwise_parent_number{0},
                                                   .widdershins_parent = widdershins_parent_number{3}},
                                                  {.name = "collapse_token_negative",
                                                   .borne = {{-1}},
                                                   .clockwise_parent = clockwise_parent_number{0},
                                                   .widdershins_parent = widdershins_parent_number{3}},
                                                  {.name = "partition_token_past_the_births",
                                                   .borne = {{0, 2}},
                                                   .clockwise_parent = clockwise_parent_number{0},
                                                   .widdershins_parent = widdershins_parent_number{3}}};
    for (birth_refusal_row const& row : refusals)
    {
        add_test("skeleton.solve_stages.births.failure.broken_link." + row.name,
                 [row] { check_births_are_refused(row); });
    }
    add_test("skeleton.solve_stages.births.walls.loop_of_a_wall_in_no_loop_is_absent",
             check_loop_of_a_wall_in_no_loop_is_absent);
    std::vector<wall_steps_row> const steps{
        {.name = "forward_in_a_loop", .from = 0, .to = 3, .expected = 3},
        {.name = "wraps_in_a_loop", .from = 3, .to = 0, .expected = 1},
        {.name = "none_from_a_wall_to_itself", .from = 1, .to = 1, .expected = 0},
        {.name = "in_the_second_loop", .from = 4, .to = 7, .expected = 3},
        {.name = "one_across_two_loops", .from = 0, .to = 5, .expected = 1},
        {.name = "from_a_wall_in_no_loop", .from = 8, .to = 0, .expected = std::nullopt},
        {.name = "to_a_wall_in_no_loop", .from = 0, .to = 8, .expected = std::nullopt},
        {.name = "both_walls_in_no_loop", .from = 8, .to = 9, .expected = std::nullopt},
        {.name = "from_a_negative_wall", .from = -1, .to = 0, .expected = std::nullopt}};
    for (wall_steps_row const& row : steps)
    {
        add_test("skeleton.solve_stages.births.walls.steps." + row.name, [row] { check_steps_between_walls(row); });
    }
    add_test("skeleton.solve_stages.births.walls.steps.unchecked_form_counts_a_wall_in_no_loop_as_one",
             check_unchecked_steps_count_a_wall_in_no_loop_as_one);
}

layer_links make_pair_on_parents(clockwise_parent_number clockwise_parent, widdershins_parent_number widdershins_parent)
{
    return make_layer({hand_birth{.clockwise_parent = clockwise_parent,
                                  .widdershins_parent = widdershins_parent,
                                  .clockwise = clockwise_number{to_token_number(1)},
                                  .widdershins = widdershins_number{to_token_number(1)},
                                  .source = 0},
                       hand_birth{.clockwise_parent = clockwise_parent,
                                  .widdershins_parent = widdershins_parent,
                                  .clockwise = clockwise_number{to_token_number(0)},
                                  .widdershins = widdershins_number{to_token_number(0)},
                                  .source = 1}});
}

// No birth is filtered for its parents being accepted: the second collapse has the accepted wall 0 as its widdershins
// parent, so the call fails with the first born, its links in place, and the layer not settled.
void check_collapse_accepted_parent_partway()
{
    solver_state state = make_linked_square_state();
    skeleton_solver::detail::accept_edges(state, make_edge_ids({0}));
    std::size_t const edge_count = state.graph.edges.size();
    layer_links layer = make_ringed_pair({.corner = birth_corner_number{2}, .source = birth_source_number{2}},
                                         {.corner = birth_corner_number{1}, .source = birth_source_number{1}});
    expect_failure(bear_ring_births(state, layer, {{0}, {1}}), step_failure_kind::accepted_parent);
    EXPECT_EQ(state.graph.edges.size(), edge_count + 1);
    expect_links(state, edge_id{8}, clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(1)});
    expect_birth_links(layer, skeleton_solver::detail::birth_token{1}, clockwise_number{8}, widdershins_number{8});
    ASSERT_EQ(layer.births.size(), 2U);
    EXPECT_FALSE(layer.births[0].is_pending);
    EXPECT_TRUE(layer.births[1].is_pending);
}

// The same for the births of a partition event: the birth with the lesser arc, 0 beside 6, is born as 8 and takes its
// ring's links, and the birth 1 with the accepted widdershins parent 0 fails.
void check_partition_accepted_parent_partway()
{
    solver_state state = make_linked_square_state();
    skeleton_solver::detail::accept_edges(state, make_edge_ids({0}));
    std::size_t const edge_count = state.graph.edges.size();
    layer_links layer =
        make_layer_beside_bisectors(state, {{.corner = birth_corner_number{2}, .member = beside_member_number{6}},
                                            {.corner = birth_corner_number{1}, .member = beside_member_number{7}}});
    expect_failure(bear_ring_births(state, layer, {{0, 1}}), step_failure_kind::accepted_parent);
    EXPECT_EQ(state.graph.edges.size(), edge_count + 1);
    expect_links(state, edge_id{8}, clockwise_number{6}, widdershins_number{6});
    expect_links(state, edge_id{6}, clockwise_number{8}, widdershins_number{8});
    ASSERT_EQ(layer.births.size(), 2U);
    EXPECT_FALSE(layer.births[0].is_pending);
    EXPECT_TRUE(layer.births[1].is_pending);
}

// Nothing is born, measured or read for a token that names no birth or a parent that is no wall: the arc of births
// whose parents are past every loop would read past the loops.
void check_births_are_refused(birth_refusal_row const& row)
{
    solver_state state = make_linked_square_state();
    std::size_t const edge_count = state.graph.edges.size();
    layer_links layer = make_pair_on_parents(row.clockwise_parent, row.widdershins_parent);
    expect_failure(bear_ring_births(state, layer, row.borne), step_failure_kind::broken_wavefront_link);
    EXPECT_EQ(state.graph.edges.size(), edge_count);
    ASSERT_EQ(layer.births.size(), 2U);
    EXPECT_TRUE(layer.births[0].is_pending);
    EXPECT_TRUE(layer.births[1].is_pending);
}

// The holed boundary's walls 0 to 3 are loop 0 and 4 to 7 loop 1; 8 and on are bisectors, and a graph with no loops
// holds no wall.
void check_loop_of_a_wall_in_no_loop_is_absent()
{
    solver_state const state = make_unlinked_holed_state();
    for (int wall = 0; wall < 8; ++wall)
    {
        EXPECT_EQ(skeleton_solver::detail::find_checked_loop(state.graph, exterior_id{wall}),
                  std::optional<loop_index>{loop_index{wall / 4}})
            << "wall " << wall;
    }
    for (int const wall : {8, 100, -1})
    {
        EXPECT_FALSE(skeleton_solver::detail::find_checked_loop(state.graph, exterior_id{wall}).has_value())
            << "wall " << wall;
    }
    skeleton_solver::graph no_loops = state.graph;
    no_loops.loops.clear();
    EXPECT_FALSE(skeleton_solver::detail::find_checked_loop(no_loops, exterior_id{0}).has_value());
}

void check_steps_between_walls(wall_steps_row const& row)
{
    solver_state const state = make_unlinked_holed_state();
    EXPECT_EQ(skeleton_solver::detail::count_checked_exterior_steps(state.graph, from_wall_id{exterior_id{row.from}},
                                                                    to_wall_id{exterior_id{row.to}}),
              row.expected);
}

void check_unchecked_steps_count_a_wall_in_no_loop_as_one()
{
    solver_state const state = make_unlinked_holed_state();
    for (int const from : {0, 8})
    {
        EXPECT_EQ(skeleton_solver::detail::count_exterior_steps(state.graph, from_wall_id{exterior_id{from}},
                                                                to_wall_id{exterior_id{9}}),
                  1)
            << "from " << from;
    }
}
}
