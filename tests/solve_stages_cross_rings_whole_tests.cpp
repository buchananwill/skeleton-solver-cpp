#include "cross_ring_runs.h"
#include "layer_links.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_whole_merge_states.h"
#include "solver_state.h"
#include "test_registry.h"
#include "third_fronts.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::division;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::merge_placement;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::third_front;
using skeleton_solver::detail::whole_merge;

void add_across_find_rows();
void add_across_bear_rows();
void check_bear_one_gap_per_run_in_run_order();
void check_bear_runs_in_the_other_order();
void check_bear_runs_read_at_the_layers_start();
void check_bear_cut_before_the_ring_bearing();
void check_bear_cut_before_the_gaps_across_rings();
void check_bear_no_cut_leaves_the_ring_bearing();
void check_bear_no_cut_leaves_the_gaps_across_rings();
void expect_births_across(layer_links const& layer, std::vector<birth_token> const& born);
void expect_gaps_across(solver_state const& state, layer_links const& layer, std::vector<birth_token> const& born);

void add_cross_ring_whole_rows()
{
    add_across_find_rows();
    add_across_bear_rows();
}

// Decisions 11 and 12: ring first in order, else across two rings, else not whole, and no merge can be both, as a
// member on a ring that holds them all and also on a touched ring counts twice, which `find_cross_ring_runs` refuses.
void add_across_find_rows()
{
    std::vector<ring_numbers> const two_rings{ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10, 11}}};
    std::vector<whole_row> const rows{
        {.name = "one_run_on_each_of_two_rings",
         .rings = two_rings,
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(0, 0), .instigator{5}, .target{9}}},
         .expected = expected_wholes{{.edges = merge_edge_numbers{{4, 5, 9}},
                                      .placement = run_pair_numbers{run_numbers{{4, 5}}, run_numbers{{9}}}}}},
        {.name = "run_on_the_ring_first_in_order_comes_first",
         .rings = {ring_numbers{{8, 9, 10, 11}}, ring_numbers{{4, 5, 6, 7}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(0, 0), .instigator{5}, .target{9}}},
         .expected = expected_wholes{{.edges = merge_edge_numbers{{4, 5, 9}},
                                      .placement = run_pair_numbers{run_numbers{{9}}, run_numbers{{4, 5}}}}}},
        {.name = "a_ring_holding_every_member_comes_before_a_touched_ring",
         .rings = {ring_numbers{{4, 5}}, ring_numbers{{4, 5, 6, 7}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(0, 0), .instigator{5}, .target{6}}},
         .expected =
             expected_wholes{{.edges = merge_edge_numbers{{4, 5, 6}}, .placement = ring_numbers{{4, 5, 6, 7}}}}},
        {.name = "across_rings_beside_one_ring_in_canonical_order",
         .rings = two_rings,
         .given = {{.distance{1}, .position = point(5, 0), .instigator{6}, .target{9}},
                   {.distance{2}, .position = point(0, 0), .instigator{4}, .target{5}}},
         .expected = expected_wholes{{.edges = merge_edge_numbers{{4, 5}}, .placement = ring_numbers{{4, 5, 6, 7}}},
                                     {.edges = merge_edge_numbers{{6, 9}},
                                      .placement = run_pair_numbers{run_numbers{{6}}, run_numbers{{9}}}}}},
        {.name = "three_rings_are_not_whole",
         .rings = {ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10, 11}}, ring_numbers{{12, 13, 14, 15}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{8}},
                   {.distance{1}, .position = point(0, 0), .instigator{8}, .target{12}}},
         .expected = std::nullopt},
        {.name = "two_runs_on_one_ring_with_a_third_are_not_whole",
         .rings = two_rings,
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{6}},
                   {.distance{1}, .position = point(0, 0), .instigator{6}, .target{9}}},
         .expected = std::nullopt},
        {.name = "a_run_that_is_its_whole_ring_is_not_whole",
         .rings = {ring_numbers{{4, 5}}, ring_numbers{{8, 9, 10, 11}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(0, 0), .instigator{5}, .target{8}}},
         .expected = std::nullopt},
        {.name = "a_member_on_no_ring_is_not_whole",
         .rings = two_rings,
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{8}},
                   {.distance{1}, .position = point(0, 0), .instigator{8}, .target{20}}},
         .expected = std::nullopt},
        {.name = "a_later_merge_with_no_placement_leaves_the_set_not_whole",
         .rings = two_rings,
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{8}},
                   {.distance{1}, .position = point(5, 0), .instigator{5}, .target{9}},
                   {.distance{1}, .position = point(5, 0), .instigator{9}, .target{20}}},
         .expected = std::nullopt},
        {.name = "merges_across_rings_sharing_an_edge_are_not_whole",
         .rings = two_rings,
         .given = {{.distance{1}, .position = point(0, 0), .instigator{5}, .target{8}},
                   {.distance{1}, .position = point(5, 0), .instigator{5}, .target{9}}},
         .expected = std::nullopt},
        {.name = "a_step_of_one_ring_places_nothing_across",
         .rings = {ring_numbers{{4, 5, 6, 7}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{9}}},
         .expected = std::nullopt}};
    for (whole_row const& row : rows)
    {
        add_test("skeleton.solve_stages.cross_rings.whole.find." + row.name, [row] { check_find_whole(row); });
    }
}

void add_across_bear_rows()
{
    add_test("skeleton.solve_stages.cross_rings.whole.bear.one_gap_per_run_in_run_order",
             check_bear_one_gap_per_run_in_run_order);
    add_test("skeleton.solve_stages.cross_rings.whole.bear.runs_in_the_other_order_bear_in_that_order",
             check_bear_runs_in_the_other_order);
    add_test("skeleton.solve_stages.cross_rings.whole.bear.runs_read_at_the_layers_start_not_from_the_arrivals",
             check_bear_runs_read_at_the_layers_start);
    add_test("skeleton.solve_stages.cross_rings.whole.bear.a_cut_comes_before_the_ring_bearing",
             check_bear_cut_before_the_ring_bearing);
    add_test("skeleton.solve_stages.cross_rings.whole.bear.a_cut_comes_before_the_gaps_across_rings",
             check_bear_cut_before_the_gaps_across_rings);
    add_test("skeleton.solve_stages.cross_rings.whole.bear.a_meeting_with_no_cut_leaves_the_ring_bearing",
             check_bear_no_cut_leaves_the_ring_bearing);
    add_test("skeleton.solve_stages.cross_rings.whole.bear.a_meeting_with_no_cut_leaves_the_gaps_across_rings",
             check_bear_no_cut_leaves_the_gaps_across_rings);
}

void check_bear_one_gap_per_run_in_run_order()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    std::vector<birth_token> const born =
        bear_arrivals(state, layer, make_whole_across(std::nullopt), arrival_numbers{{9, 10, 13}});
    expect_gaps_across(state, layer, born);
}

// The same gaps with the runs the other way about, so that 13's gap is borne first.
void check_bear_runs_in_the_other_order()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    whole_merge const whole{
        .merge = make_origin_merge({9, 10, 13}),
        .placement = merge_placement{make_cross_runs(run_pair_numbers{run_numbers{{13}}, run_numbers{{9, 10}}})},
        .meeting = std::nullopt};
    std::vector<birth_token> const born = bear_arrivals(state, layer, whole, arrival_numbers{{9, 10, 13}});
    expect_births(layer, born,
                  {{.clockwise_parent = clockwise_parent_number{5},
                    .widdershins_parent = widdershins_parent_number{0},
                    .clockwise = clockwise_number{14},
                    .widdershins = widdershins_number{8},
                    .source = 1},
                   {.clockwise_parent = clockwise_parent_number{2},
                    .widdershins_parent = widdershins_parent_number{4},
                    .clockwise = clockwise_number{11},
                    .widdershins = widdershins_number{12},
                    .source = 1}});
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{10, 1}, {13, 0}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{9, 0}, {13, 1}}));
    expect_retired(state, {9, 10, 13});
}

// 10 is no arrival, yet the run that was read holds it, so the gaps still leave from 10 where a bearing read from the
// arrivals would leave from 9, with clockwise wall 1.
void check_bear_runs_read_at_the_layers_start()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    std::vector<birth_token> const born =
        bear_arrivals(state, layer, make_whole_across(std::nullopt), arrival_numbers{{9, 13}});
    expect_births_across(layer, born);
    expect_retired(state, {9, 13});
    expect_links(state, edge_id{10}, clockwise_number{11}, widdershins_number{9});
}

// Decision 18 on a ring: the cut bears two births where the ring bearing would bear the one of
// `check_bear_no_cut_leaves_the_ring_bearing`, at the merge's position, the origin, and not at node 1's.
void check_bear_cut_before_the_ring_bearing()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    std::vector<birth_token> const born = bear_arrivals(
        state, layer, make_whole_on_outer_ring(third_front{.splits = {}, .cut = make_cut_on_outer_ring()}),
        arrival_numbers{{9, 10}});
    expect_births(layer, born,
                  {{.clockwise_parent = clockwise_parent_number{2},
                    .widdershins_parent = widdershins_parent_number{6},
                    .clockwise = clockwise_number{11},
                    .widdershins = widdershins_number{12},
                    .source = 1},
                   {.clockwise_parent = clockwise_parent_number{6},
                    .widdershins_parent = widdershins_parent_number{0},
                    .clockwise = clockwise_number{13},
                    .widdershins = widdershins_number{8},
                    .source = 1}});
    expect_division(layer, birth_token{0},
                    division{.wall = exterior_id{6}, .position = point(0, 0), .after = birth_token{1}});
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{10, 0}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{9, 1}}));
    expect_retired(state, {9, 10});
    expect_links(state, edge_id{8}, clockwise_number{to_token_number(1)}, widdershins_number{11});
    expect_links(state, edge_id{11}, clockwise_number{8}, widdershins_number{to_token_number(0)});
    expect_links(state, edge_id{12}, clockwise_number{to_token_number(0)}, widdershins_number{15});
    expect_links(state, edge_id{13}, clockwise_number{14}, widdershins_number{to_token_number(1)});
}

void check_bear_cut_before_the_gaps_across_rings()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    std::vector<birth_token> const born =
        bear_arrivals(state, layer, make_whole_across(third_front{.splits = {}, .cut = make_cut_across()}),
                      arrival_numbers{{9, 10, 13}});
    expect_cut_across(state, layer, born);
}

// A meeting with no cut is refused before a solve bears it, and bears as upstream's `onWall?.ok` reads it.
void check_bear_no_cut_leaves_the_ring_bearing()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    std::vector<birth_token> const born =
        bear_arrivals(state, layer, make_whole_on_outer_ring(third_front{.splits = {}, .cut = std::nullopt}),
                      arrival_numbers{{9, 10}});
    expect_births(layer, born,
                  {{.clockwise_parent = clockwise_parent_number{2},
                    .widdershins_parent = widdershins_parent_number{0},
                    .clockwise = clockwise_number{11},
                    .widdershins = widdershins_number{8},
                    .source = 1}});
    EXPECT_TRUE(layer.divisions.empty());
    expect_retired(state, {9, 10});
}

void check_bear_no_cut_leaves_the_gaps_across_rings()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    std::vector<birth_token> const born = bear_arrivals(
        state, layer, make_whole_across(third_front{.splits = {}, .cut = std::nullopt}), arrival_numbers{{9, 10, 13}});
    expect_gaps_across(state, layer, born);
}

void expect_births_across(layer_links const& layer, std::vector<birth_token> const& born)
{
    expect_births(layer, born,
                  {{.clockwise_parent = clockwise_parent_number{2},
                    .widdershins_parent = widdershins_parent_number{4},
                    .clockwise = clockwise_number{11},
                    .widdershins = widdershins_number{12},
                    .source = 1},
                   {.clockwise_parent = clockwise_parent_number{5},
                    .widdershins_parent = widdershins_parent_number{0},
                    .clockwise = clockwise_number{14},
                    .widdershins = widdershins_number{8},
                    .source = 1}});
}

void expect_gaps_across(solver_state const& state, layer_links const& layer, std::vector<birth_token> const& born)
{
    expect_births_across(layer, born);
    EXPECT_TRUE(layer.divisions.empty());
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{10, 0}, {13, 1}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{9, 1}, {13, 0}}));
    expect_retired(state, {9, 10, 13});
    expect_links(state, edge_id{8}, clockwise_number{to_token_number(1)}, widdershins_number{11});
    expect_links(state, edge_id{11}, clockwise_number{8}, widdershins_number{to_token_number(0)});
    expect_links(state, edge_id{12}, clockwise_number{to_token_number(0)}, widdershins_number{15});
    expect_links(state, edge_id{14}, clockwise_number{15}, widdershins_number{to_token_number(1)});
}
}
