#include "collision_event.h"
#include "cross_ring_runs.h"
#include "layer_links.h"
#include "merge_types.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "third_fronts.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::cross_ring_runs;
using skeleton_solver::detail::division;
using skeleton_solver::detail::facing_gap;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::merge_arrivals;
using skeleton_solver::detail::merge_placement;
using skeleton_solver::detail::merge_run;
using skeleton_solver::detail::merge_termination;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::third_front;
using skeleton_solver::detail::third_front_cut;
using skeleton_solver::detail::wavefront_ring;
using skeleton_solver::detail::wavefront_segment;
using skeleton_solver::detail::whole_merge;

using run_pair_numbers = std::array<run_numbers, 2>; // the run on the ring first in order, then the other
using placement_numbers = std::variant<ring_numbers, run_pair_numbers>;

struct placed_numbers
{
    merge_edge_numbers edges;
    placement_numbers placement;
};

struct across_whole_row
{
    std::string name;
    std::vector<ring_numbers> rings;
    std::vector<hand_event> given;
    std::optional<std::vector<placed_numbers>> expected; // absent where the events are not whole
};

struct attached_cut
{
    arrival_numbers last_arrivals; // of the gaps, in their order
    facing_gap facing;
    exterior_id wall;
};

void add_across_find_rows();
void add_across_bear_rows();
void add_attach_rows();
void check_find_across(across_whole_row const& row);
void expect_placed(whole_merge const& placed, placed_numbers const& expected, std::string const& name);
void check_bear_one_gap_per_run_in_run_order();
void check_bear_runs_in_the_other_order();
void check_bear_runs_read_at_the_layers_start();
void check_bear_cut_before_the_ring_bearing();
void check_bear_cut_before_the_gaps_across_rings();
void check_bear_no_cut_leaves_the_ring_bearing();
void check_bear_no_cut_leaves_the_gaps_across_rings();
void check_attach_each_merge_takes_its_own_meeting();
void check_attach_across_rings_reads_its_two_runs();
void check_attach_refused_meeting_has_no_cut();
void check_attach_no_event_leaves_no_meeting();
void check_find_whole_events_attaches_none();
void check_attach_reads_before_anything_resolves();
[[nodiscard]] cross_ring_runs make_cross_runs(std::vector<run_numbers> const& runs);
[[nodiscard]] whole_merge make_plain_whole_across();
[[nodiscard]] whole_merge make_plain_whole_on_outer_ring();
[[nodiscard]] third_front_cut make_cut_across();
[[nodiscard]] wavefront_segment make_segment_on_wall_two();
[[nodiscard]] std::vector<birth_token> bear_arrivals(solver_state& state, layer_links& layer, whole_merge const& whole,
                                                     arrival_numbers const& arrivals);
void expect_births_across(layer_links const& layer, std::vector<birth_token> const& born);
void expect_gaps_across(solver_state const& state, layer_links const& layer, std::vector<birth_token> const& born);
void expect_cut_across(solver_state const& state, layer_links const& layer, std::vector<birth_token> const& born);
void expect_attached_splits(whole_merge const& whole, hand_instigator first, std::size_t count);
void expect_attached_cut(whole_merge const& whole, attached_cut const& expected);

void add_cross_ring_whole_rows()
{
    add_across_find_rows();
    add_across_bear_rows();
    add_attach_rows();
}

// Decisions 11 and 12: ring first in order, else across two rings, else not whole. No merge can be both, as a member
// on a ring that holds them all and also on a touched ring counts twice, which `find_cross_ring_runs` refuses.
void add_across_find_rows()
{
    std::vector<ring_numbers> const two_rings{ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10, 11}}};
    std::vector<across_whole_row> const rows{
        {.name = "one_run_on_each_of_two_rings",
         .rings = two_rings,
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(0, 0), .instigator{5}, .target{9}}},
         .expected =
             std::vector<placed_numbers>{{.edges = merge_edge_numbers{{4, 5, 9}},
                                          .placement = run_pair_numbers{run_numbers{{4, 5}}, run_numbers{{9}}}}}},
        {.name = "run_on_the_ring_first_in_order_comes_first",
         .rings = {ring_numbers{{8, 9, 10, 11}}, ring_numbers{{4, 5, 6, 7}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(0, 0), .instigator{5}, .target{9}}},
         .expected =
             std::vector<placed_numbers>{{.edges = merge_edge_numbers{{4, 5, 9}},
                                          .placement = run_pair_numbers{run_numbers{{9}}, run_numbers{{4, 5}}}}}},
        {.name = "a_ring_holding_every_member_comes_before_a_touched_ring",
         .rings = {ring_numbers{{4, 5}}, ring_numbers{{4, 5, 6, 7}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(0, 0), .instigator{5}, .target{6}}},
         .expected = std::vector<placed_numbers>{{.edges = merge_edge_numbers{{4, 5, 6}},
                                                  .placement = ring_numbers{{4, 5, 6, 7}}}}},
        {.name = "across_rings_beside_one_ring_in_canonical_order",
         .rings = two_rings,
         .given = {{.distance{1}, .position = point(5, 0), .instigator{6}, .target{9}},
                   {.distance{2}, .position = point(0, 0), .instigator{4}, .target{5}}},
         .expected =
             std::vector<placed_numbers>{{.edges = merge_edge_numbers{{4, 5}}, .placement = ring_numbers{{4, 5, 6, 7}}},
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
    for (across_whole_row const& row : rows)
    {
        add_test("skeleton.solve_stages.cross_rings.whole.find." + row.name, [row] { check_find_across(row); });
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

void add_attach_rows()
{
    add_test("skeleton.solve_stages.third_fronts.attach.each_merge_takes_its_own_meeting",
             check_attach_each_merge_takes_its_own_meeting);
    add_test("skeleton.solve_stages.third_fronts.attach.a_placement_across_rings_reads_its_two_runs",
             check_attach_across_rings_reads_its_two_runs);
    add_test("skeleton.solve_stages.third_fronts.attach.a_refused_meeting_is_attached_with_no_cut",
             check_attach_refused_meeting_has_no_cut);
    add_test("skeleton.solve_stages.third_fronts.attach.no_event_leaves_every_merge_without_a_meeting",
             check_attach_no_event_leaves_no_meeting);
    add_test("skeleton.solve_stages.third_fronts.attach.find_whole_events_attaches_none",
             check_find_whole_events_attaches_none);
    add_test("skeleton.solve_stages.third_fronts.attach.read_before_anything_resolves_and_bears_as_read",
             check_attach_reads_before_anything_resolves);
}

void check_find_across(across_whole_row const& row)
{
    solver_state const state = make_linked_square_state();
    std::vector<collision_event> const events = make_hand_events(row.given);
    std::vector<wavefront_ring> const rings = make_rings(row.rings);
    step_result<std::optional<std::vector<whole_merge>>> const result =
        skeleton_solver::detail::find_whole_events(state, rings, events);
    ASSERT_TRUE(std::holds_alternative<std::optional<std::vector<whole_merge>>>(result))
        << "a failure where a verdict was expected";
    auto const& whole = std::get<std::optional<std::vector<whole_merge>>>(result);
    if (!row.expected.has_value())
    {
        EXPECT_FALSE(whole.has_value()) << "merges where none were whole";
        return;
    }
    if (!whole.has_value())
    {
        ADD_FAILURE() << "no merges where the events were whole";
        return;
    }
    std::vector<placed_numbers> const& expected = row.expected.value();
    ASSERT_EQ(whole->size(), expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index)
    {
        expect_placed(whole->at(index), expected[index], "merge " + std::to_string(index));
    }
}

void expect_placed(whole_merge const& placed, placed_numbers const& expected, std::string const& name)
{
    EXPECT_EQ(list_ids(placed.merge.edges), expected.edges.value) << name << " edges";
    EXPECT_FALSE(placed.meeting.has_value()) << name << " meeting";
    if (std::holds_alternative<ring_numbers>(expected.placement))
    {
        ASSERT_TRUE(std::holds_alternative<wavefront_ring>(placed.placement)) << name << " is not on a ring";
        EXPECT_EQ(list_ids(std::get<wavefront_ring>(placed.placement).value),
                  std::get<ring_numbers>(expected.placement).value)
            << name << " ring";
        return;
    }
    ASSERT_TRUE(std::holds_alternative<cross_ring_runs>(placed.placement)) << name << " is not across rings";
    auto const& runs = std::get<cross_ring_runs>(placed.placement);
    auto const& expected_runs = std::get<run_pair_numbers>(expected.placement);
    EXPECT_EQ(list_ids(runs[0].value), expected_runs[0].value) << name << " first run";
    EXPECT_EQ(list_ids(runs[1].value), expected_runs[1].value) << name << " second run";
}

// Decision 21 on the holed state: the runs 9, 10 and 13 give {cw: 2, ws: 4} from 10 to 13, then {cw: 5, ws: 0} from 13
// to 9, each standing between the outer neighbours, and all three arrivals retire once.
void check_bear_one_gap_per_run_in_run_order()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    std::vector<birth_token> const born =
        bear_arrivals(state, layer, make_plain_whole_across(), arrival_numbers{{9, 10, 13}});
    expect_gaps_across(state, layer, born);
}

// The same gaps with the runs the other way about, so that 13's gap is borne first.
void check_bear_runs_in_the_other_order()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    whole_merge const whole{.merge = make_origin_merge({9, 10, 13}),
                            .placement = merge_placement{make_cross_runs({run_numbers{{13}}, run_numbers{{9, 10}}})},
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

// 10 is no arrival, yet the run that was read holds it: the gaps still leave from 10, and only the arrivals retire. A
// bearing read from the arrivals would leave from 9, with clockwise wall 1.
void check_bear_runs_read_at_the_layers_start()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    std::vector<birth_token> const born =
        bear_arrivals(state, layer, make_plain_whole_across(), arrival_numbers{{9, 13}});
    expect_births_across(layer, born);
    expect_retired(state, {9, 13});
    expect_links(state, edge_id{10}, clockwise_number{11}, widdershins_number{9});
}

// Decision 18 on a ring: the cut bears two births where the ring bearing would bear the one of
// `check_bear_no_cut_leaves_the_ring_bearing`. The cut lies at the merge's position, the origin, and not at node 1's.
void check_bear_cut_before_the_ring_bearing()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    third_front_cut const cut{
        .gaps = {make_hand_merge_gap(gap_last_number{10}, gap_first_number{9}, clockwise_parent_number{2},
                                     widdershins_parent_number{0})},
        .facing = facing_gap{0},
        .segment = make_square_segment(exterior_id{6}, segment_from_id{edge_id{12}}, segment_to_id{edge_id{13}})};
    whole_merge whole = make_plain_whole_on_outer_ring();
    whole.meeting = third_front{.splits = {}, .cut = cut};
    std::vector<birth_token> const born = bear_arrivals(state, layer, whole, arrival_numbers{{9, 10}});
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
    whole_merge whole = make_plain_whole_across();
    whole.meeting = third_front{.splits = {}, .cut = make_cut_across()};
    std::vector<birth_token> const born = bear_arrivals(state, layer, whole, arrival_numbers{{9, 10, 13}});
    expect_cut_across(state, layer, born);
}

// A meeting with no cut is refused before a solve bears it, and bears as upstream's `onWall?.ok` reads it.
void check_bear_no_cut_leaves_the_ring_bearing()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    whole_merge whole = make_plain_whole_on_outer_ring();
    whole.meeting = third_front{.splits = {}, .cut = std::nullopt};
    std::vector<birth_token> const born = bear_arrivals(state, layer, whole, arrival_numbers{{9, 10}});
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
    whole_merge whole = make_plain_whole_across();
    whole.meeting = third_front{.splits = {}, .cut = std::nullopt};
    std::vector<birth_token> const born = bear_arrivals(state, layer, whole, arrival_numbers{{9, 10, 13}});
    expect_gaps_across(state, layer, born);
}

// The split by 9 meets the first merge. The split by 14 ends on the second merge's 15, so it is a re-report and no
// meeting, and it comes first so that the first merge's is not read by position.
void check_attach_each_merge_takes_its_own_meeting()
{
    solver_state const state = make_linked_holed_state();
    std::vector<whole_merge> merges{make_plain_whole_on_outer_ring(),
                                    whole_merge{.merge = make_origin_merge({14, 15}),
                                                .placement = merge_placement{make_ring(ring_numbers{{12, 13, 14, 15}})},
                                                .meeting = std::nullopt}};
    std::vector<collision_event> const events{
        make_member_split(hand_instigator{14},
                          make_square_segment(exterior_id{0}, segment_from_id{edge_id{15}}, segment_to_id{edge_id{8}})),
        make_member_split(hand_instigator{9}, make_square_segment(exterior_id{6}, segment_from_id{edge_id{12}},
                                                                  segment_to_id{edge_id{13}}))};
    skeleton_solver::detail::attach_third_fronts(state, merges, events);
    expect_attached_splits(merges[0], hand_instigator{9}, 1U);
    expect_attached_cut(merges[0],
                        {.last_arrivals = arrival_numbers{{10}}, .facing = facing_gap{0}, .wall = exterior_id{6}});
    EXPECT_FALSE(merges[1].meeting.has_value());
}

void check_attach_across_rings_reads_its_two_runs()
{
    solver_state const state = make_linked_holed_state();
    std::vector<whole_merge> merges{make_plain_whole_across()};
    std::vector<collision_event> const events{make_member_split(hand_instigator{13}, make_segment_on_wall_two())};
    skeleton_solver::detail::attach_third_fronts(state, merges, events);
    expect_attached_splits(merges[0], hand_instigator{13}, 1U);
    expect_attached_cut(merges[0],
                        {.last_arrivals = arrival_numbers{{10, 13}}, .facing = facing_gap{1}, .wall = exterior_id{2}});
}

// Decision 17 reads a meeting that stays refused, so it is attached with no cut rather than dropped.
void check_attach_refused_meeting_has_no_cut()
{
    solver_state const state = make_linked_holed_state();
    std::vector<whole_merge> merges{make_plain_whole_on_outer_ring()};
    std::vector<collision_event> const events{
        make_member_split(hand_instigator{10}, make_square_segment(exterior_id{4}, segment_from_id{edge_id{12}},
                                                                   segment_to_id{edge_id{13}})),
        make_member_split(hand_instigator{9}, make_square_segment(exterior_id{6}, segment_from_id{edge_id{12}},
                                                                  segment_to_id{edge_id{13}}))};
    skeleton_solver::detail::attach_third_fronts(state, merges, events);
    expect_attached_splits(merges[0], hand_instigator{9}, 2U);
    std::optional<third_front> const& meeting = merges[0].meeting;
    EXPECT_FALSE(meeting.has_value() && meeting->cut.has_value());
}

void check_attach_no_event_leaves_no_meeting()
{
    solver_state const state = make_linked_holed_state();
    std::vector<whole_merge> merges{make_plain_whole_on_outer_ring(), make_plain_whole_across()};
    std::vector<collision_event> const events;
    skeleton_solver::detail::attach_third_fronts(state, merges, events);
    EXPECT_FALSE(merges[0].meeting.has_value());
    EXPECT_FALSE(merges[1].meeting.has_value());
}

// Decision 13: finding the merges attaches nothing, even on several rings with a split that meets one; the attaching
// is a step of its own, which reads the placement that was found.
void check_find_whole_events_attaches_none()
{
    solver_state const state = make_linked_holed_state();
    std::vector<wavefront_ring> const rings =
        make_rings({ring_numbers{{8, 9, 10, 11}}, ring_numbers{{12, 13, 14, 15}}});
    std::vector<collision_event> events =
        make_hand_events({{.distance{1}, .position = point(0, 0), .instigator{9}, .target{10}},
                          {.distance{1}, .position = point(0, 0), .instigator{10}, .target{13}}});
    events.push_back(make_member_split(hand_instigator{13}, make_segment_on_wall_two()));
    step_result<std::optional<std::vector<whole_merge>>> result =
        skeleton_solver::detail::find_whole_events(state, rings, events);
    ASSERT_TRUE(std::holds_alternative<std::optional<std::vector<whole_merge>>>(result))
        << "a failure where a verdict was expected";
    auto& found = std::get<std::optional<std::vector<whole_merge>>>(result);
    if (!found.has_value())
    {
        ADD_FAILURE() << "no merges where the events were whole";
        return;
    }
    ASSERT_EQ(found->size(), 1U);
    EXPECT_FALSE(found->front().meeting.has_value());
    skeleton_solver::detail::attach_third_fronts(state, *found, events);
    expect_attached_cut(found->front(),
                        {.last_arrivals = arrival_numbers{{10, 13}}, .facing = facing_gap{1}, .wall = exterior_id{2}});
}

// Decision 13: the arrivals are accepted after the reading, as resolving a merge accepts them, and the cut bears as it
// was read. Where it was read again after that, over the unaccepted members alone, no run would remain.
void check_attach_reads_before_anything_resolves()
{
    solver_state state = make_linked_holed_state();
    std::vector<whole_merge> merges{make_plain_whole_across()};
    std::vector<collision_event> const events{make_member_split(hand_instigator{13}, make_segment_on_wall_two())};
    skeleton_solver::detail::attach_third_fronts(state, merges, events);
    for (int const id : {9, 10, 13})
    {
        accept_hand_edge(state, edge_id{id});
    }
    layer_links layer;
    std::vector<birth_token> const born = bear_arrivals(state, layer, merges[0], arrival_numbers{{9, 10, 13}});
    expect_cut_across(state, layer, born);
}

cross_ring_runs make_cross_runs(std::vector<run_numbers> const& runs)
{
    std::vector<merge_run> const made = make_runs(runs);
    return cross_ring_runs{made[0], made[1]};
}

whole_merge make_plain_whole_across()
{
    return whole_merge{.merge = make_origin_merge({9, 10, 13}),
                       .placement = merge_placement{make_cross_runs({run_numbers{{9, 10}}, run_numbers{{13}}})},
                       .meeting = std::nullopt};
}

whole_merge make_plain_whole_on_outer_ring()
{
    return whole_merge{.merge = make_origin_merge({9, 10}),
                       .placement = merge_placement{make_ring(ring_numbers{{8, 9, 10, 11}})},
                       .meeting = std::nullopt};
}

// The cut `make_plain_whole_across`'s merge takes from a split by 13 on wall 2: the second gap faces.
third_front_cut make_cut_across()
{
    return third_front_cut{.gaps = {make_hand_merge_gap(gap_last_number{10}, gap_first_number{13},
                                                        clockwise_parent_number{2}, widdershins_parent_number{4}),
                                    make_hand_merge_gap(gap_last_number{13}, gap_first_number{9},
                                                        clockwise_parent_number{5}, widdershins_parent_number{0})},
                           .facing = facing_gap{1},
                           .segment = make_segment_on_wall_two()};
}

wavefront_segment make_segment_on_wall_two()
{
    return make_square_segment(exterior_id{2}, segment_from_id{edge_id{11}}, segment_to_id{edge_id{8}});
}

std::vector<birth_token> bear_arrivals(solver_state& state, layer_links& layer, whole_merge const& whole,
                                       arrival_numbers const& arrivals)
{
    return skeleton_solver::detail::bear_whole_merge(
        state, layer, whole,
        merge_termination{.arrivals = merge_arrivals{make_edge_ids(arrivals.value)}, .node = node_id{1}});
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

// Decision 19 on `make_cut_across`: the clear gap first, then the cut of wall 2's segment from 11 to 8, in place of the
// facing gap's one bisector, at the merge's position, the origin, and not at node 1's.
void expect_cut_across(solver_state const& state, layer_links const& layer, std::vector<birth_token> const& born)
{
    expect_births(layer, born,
                  {{.clockwise_parent = clockwise_parent_number{2},
                    .widdershins_parent = widdershins_parent_number{4},
                    .clockwise = clockwise_number{11},
                    .widdershins = widdershins_number{12},
                    .source = 1},
                   {.clockwise_parent = clockwise_parent_number{5},
                    .widdershins_parent = widdershins_parent_number{2},
                    .clockwise = clockwise_number{14},
                    .widdershins = widdershins_number{11},
                    .source = 1},
                   {.clockwise_parent = clockwise_parent_number{2},
                    .widdershins_parent = widdershins_parent_number{0},
                    .clockwise = clockwise_number{8},
                    .widdershins = widdershins_number{8},
                    .source = 1}});
    expect_division(layer, birth_token{1},
                    division{.wall = exterior_id{2}, .position = point(0, 0), .after = birth_token{2}});
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{10, 0}, {13, 1}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{9, 2}, {13, 0}}));
    expect_retired(state, {9, 10, 13});
    expect_links(state, edge_id{8}, clockwise_number{to_token_number(2)}, widdershins_number{to_token_number(2)});
    expect_links(state, edge_id{11}, clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(0)});
    expect_links(state, edge_id{12}, clockwise_number{to_token_number(0)}, widdershins_number{15});
    expect_links(state, edge_id{14}, clockwise_number{15}, widdershins_number{to_token_number(1)});
}

void expect_attached_splits(whole_merge const& whole, hand_instigator first, std::size_t count)
{
    if (!whole.meeting.has_value())
    {
        ADD_FAILURE() << "no meeting where a split meets the merge";
        return;
    }
    ASSERT_EQ(whole.meeting->splits.size(), count);
    EXPECT_EQ(whole.meeting->splits.front().edges.instigator.value.value, first.value);
}

void expect_attached_cut(whole_merge const& whole, attached_cut const& expected)
{
    bool const has_cut = whole.meeting.has_value() && whole.meeting->cut.has_value();
    if (!has_cut)
    {
        ADD_FAILURE() << "no cut where the meeting resolves";
        return;
    }
    third_front_cut const& cut = *whole.meeting->cut;
    std::vector<int> last_arrivals;
    last_arrivals.reserve(cut.gaps.size());
    for (skeleton_solver::detail::merge_gap const gap : cut.gaps)
    {
        last_arrivals.push_back(gap.last_arrival.value.value);
    }
    EXPECT_EQ(last_arrivals, expected.last_arrivals.value);
    EXPECT_EQ(cut.facing.value, expected.facing.value);
    EXPECT_EQ(cut.segment.wall.value, expected.wall.value);
}
}
