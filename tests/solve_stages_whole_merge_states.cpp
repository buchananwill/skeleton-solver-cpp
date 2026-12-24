#include "solve_stages_whole_merge_states.h"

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
#include "solver_state.h"
#include "third_fronts.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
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
using skeleton_solver::detail::merge_gap;
using skeleton_solver::detail::merge_placement;
using skeleton_solver::detail::merge_run;
using skeleton_solver::detail::merge_termination;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::third_front;
using skeleton_solver::detail::third_front_cut;
using skeleton_solver::detail::wavefront_ring;
using skeleton_solver::detail::wavefront_segment;
using skeleton_solver::detail::whole_merge;

void expect_placed(whole_merge const& placed, placed_numbers const& expected, std::string_view what);
[[nodiscard]] std::vector<int> list_instigators(std::vector<collision_event> const& splits);
void expect_same_cut(third_front_cut const& actual, third_front_cut const& expected);
void expect_same_gap(merge_gap actual, merge_gap expected, std::string_view what);

void check_find_whole(whole_row const& row)
{
    solver_state const state = make_linked_square_state();
    std::vector<collision_event> const events = make_hand_events(row.given);
    std::vector<wavefront_ring> const rings = make_rings(row.rings);
    whole_result const result = skeleton_solver::detail::find_whole_events(state, rings, events);
    std::optional<whole_verdict> const verdict = expect_some(result);
    if (!verdict.has_value())
    {
        return;
    }
    whole_verdict const& whole = *verdict;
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
    expected_wholes const& expected = row.expected.value();
    ASSERT_EQ(whole->size(), expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index)
    {
        expect_placed(whole->at(index), expected[index], "merge " + std::to_string(index));
    }
}

void expect_placed(whole_merge const& placed, placed_numbers const& expected, std::string_view what)
{
    EXPECT_EQ(list_ids(placed.merge.edges), expected.edges.value) << what << " edges";
    EXPECT_FALSE(placed.meeting.has_value()) << what << " meeting";
    if (std::holds_alternative<ring_numbers>(expected.placement))
    {
        ASSERT_TRUE(std::holds_alternative<wavefront_ring>(placed.placement)) << what << " is not on a ring";
        EXPECT_EQ(list_ids(std::get<wavefront_ring>(placed.placement).value),
                  std::get<ring_numbers>(expected.placement).value)
            << what << " ring";
        return;
    }
    ASSERT_TRUE(std::holds_alternative<cross_ring_runs>(placed.placement)) << what << " is not across rings";
    auto const& runs = std::get<cross_ring_runs>(placed.placement);
    auto const& expected_runs = std::get<run_pair_numbers>(expected.placement);
    EXPECT_EQ(list_ids(runs[0].value), expected_runs[0].value) << what << " first run";
    EXPECT_EQ(list_ids(runs[1].value), expected_runs[1].value) << what << " second run";
}

std::vector<int> list_instigators(std::vector<collision_event> const& splits)
{
    std::vector<int> instigators;
    std::ranges::transform(splits, std::back_inserter(instigators),
                           [](collision_event const& split) { return split.edges.instigator.value.value; });
    return instigators;
}

void expect_third_front(std::optional<third_front> const& actual, std::optional<expected_third_front> const& expected)
{
    ASSERT_EQ(actual.has_value(), expected.has_value()) << "whether a third front was found";
    bool const are_both_found = actual.has_value() && expected.has_value();
    if (!are_both_found)
    {
        return;
    }
    EXPECT_EQ(list_instigators(actual->splits), expected->instigators);
    ASSERT_EQ(actual->cut.has_value(), expected->cut.has_value()) << "whether the meeting has a cut";
    bool const are_both_cut = actual->cut.has_value() && expected->cut.has_value();
    if (!are_both_cut)
    {
        return;
    }
    expect_same_cut(*actual->cut, *expected->cut);
}

void expect_same_cut(third_front_cut const& actual, third_front_cut const& expected)
{
    ASSERT_EQ(actual.gaps.size(), expected.gaps.size()) << "the cut's gaps";
    for (std::size_t index = 0; index < actual.gaps.size(); ++index)
    {
        expect_same_gap(actual.gaps[index], expected.gaps[index], "gap " + std::to_string(index));
    }
    EXPECT_EQ(actual.facing.value, expected.facing.value) << "the facing gap";
    EXPECT_EQ(actual.segment.wall.value, expected.segment.wall.value) << "the segment's wall";
    EXPECT_EQ(actual.segment.from.value.value, expected.segment.from.value.value) << "the segment's from";
    EXPECT_EQ(actual.segment.to.value.value, expected.segment.to.value.value) << "the segment's to";
}

void expect_same_gap(merge_gap actual, merge_gap expected, std::string_view what)
{
    EXPECT_EQ(actual.last_arrival.value.value, expected.last_arrival.value.value) << what << " last arrival";
    EXPECT_EQ(actual.first_departure.value.value, expected.first_departure.value.value) << what << " first departure";
    EXPECT_EQ(actual.clockwise_wall.value.value, expected.clockwise_wall.value.value) << what << " clockwise wall";
    EXPECT_EQ(actual.widdershins_wall.value.value, expected.widdershins_wall.value.value)
        << what << " widdershins wall";
}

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
    // The cut lies at the merge's position, the origin, and not at node 1's.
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

whole_merge make_ring_merge(merge_edge_numbers const& edges, ring_numbers const& ring,
                            std::optional<third_front> meeting)
{
    return whole_merge{.merge = make_origin_merge(edges.value),
                       .placement = merge_placement{make_ring(ring)},
                       .meeting = std::move(meeting)};
}

merge_termination make_termination(arrival_numbers const& arrivals, node_id node)
{
    return merge_termination{.arrivals = merge_arrivals{make_edge_ids(arrivals.value)}, .node = node};
}

cross_ring_runs make_cross_runs(run_pair_numbers const& runs)
{
    return cross_ring_runs{merge_run{make_edge_ids(runs[0].value)}, merge_run{make_edge_ids(runs[1].value)}};
}

whole_merge make_whole_across(std::optional<third_front> meeting)
{
    return whole_merge{.merge = make_origin_merge({9, 10, 13}),
                       .placement =
                           merge_placement{make_cross_runs(run_pair_numbers{run_numbers{{9, 10}}, run_numbers{{13}}})},
                       .meeting = std::move(meeting)};
}

whole_merge make_whole_on_outer_ring(std::optional<third_front> meeting)
{
    return make_ring_merge(merge_edge_numbers{{9, 10}}, ring_numbers{{8, 9, 10, 11}}, std::move(meeting));
}

wavefront_segment make_segment_on_wall_two()
{
    return make_square_segment(exterior_id{2}, segment_from_id{edge_id{11}}, segment_to_id{edge_id{8}});
}

wavefront_segment make_segment_on_wall_six()
{
    return make_square_segment(exterior_id{6}, segment_from_id{edge_id{12}}, segment_to_id{edge_id{13}});
}

third_front_cut make_cut_across()
{
    return third_front_cut{.gaps = {make_hand_merge_gap(gap_last_number{10}, gap_first_number{13},
                                                        clockwise_parent_number{2}, widdershins_parent_number{4}),
                                    make_hand_merge_gap(gap_last_number{13}, gap_first_number{9},
                                                        clockwise_parent_number{5}, widdershins_parent_number{0})},
                           .facing = facing_gap{1},
                           .segment = make_segment_on_wall_two()};
}

third_front_cut make_cut_on_outer_ring()
{
    return third_front_cut{.gaps = {make_hand_merge_gap(gap_last_number{10}, gap_first_number{9},
                                                        clockwise_parent_number{2}, widdershins_parent_number{0})},
                           .facing = facing_gap{0},
                           .segment = make_segment_on_wall_six()};
}

std::vector<birth_token> bear_arrivals(solver_state& state, layer_links& layer, whole_merge const& whole,
                                       arrival_numbers const& arrivals)
{
    return skeleton_solver::detail::bear_whole_merge(state, layer, whole, make_termination(arrivals, node_id{1}));
}
}
