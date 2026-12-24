#include "coincident_events.h"
#include "collision_event.h"
#include "cross_ring_runs.h"
#include "merge_types.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "third_fronts.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::cross_ring_runs;
using skeleton_solver::detail::facing_gap;
using skeleton_solver::detail::merge_gap;
using skeleton_solver::detail::merge_placement;
using skeleton_solver::detail::merge_run;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::third_front;
using skeleton_solver::detail::third_front_cut;
using skeleton_solver::detail::wavefront_segment;

struct meeting_row
{
    std::string name;
    collision_event event;
    bool expected{false};
};

struct expected_third_front
{
    std::vector<int> instigators; // of the splits, in their order
    std::optional<third_front_cut> cut;
};

struct third_front_row
{
    std::string name;
    merge_edge_numbers merge;
    merge_placement placement;
    std::vector<collision_event> events;
    std::vector<int> accepted;
    std::optional<expected_third_front> expected; // absent where no event meets the merge
};

void add_meeting_rows();
void add_find_third_front_rows();
void check_meeting(meeting_row const& row);
void check_find_third_front(third_front_row const& row);
// A split by `instigator` of `segment`, whose wall is its target.
[[nodiscard]] collision_event make_member_split(strike_instigator_number instigator, wavefront_segment segment);
// A merge event of 9 and 10 that carries a struck segment, one that a split by 9 would meet.
[[nodiscard]] collision_event make_struck_merge_event();
[[nodiscard]] std::vector<int> list_instigators(std::vector<collision_event> const& splits);
void expect_third_front(std::optional<third_front> const& actual, std::optional<expected_third_front> const& expected);
void expect_same_cut(third_front_cut const& actual, third_front_cut const& expected);
void expect_same_gap(merge_gap actual, merge_gap expected, std::string_view what);

void add_third_front_find_rows()
{
    add_meeting_rows();
    add_find_third_front_rows();
}

// Decision 13, on the merge of 9 and 10: a split meets it where its instigator is a member and neither end of its
// struck segment is.
void add_meeting_rows()
{
    std::vector<meeting_row> const rows{
        {.name = "member_strikes_a_segment_off_the_merge",
         .event = make_member_split(
             strike_instigator_number{9},
             make_square_segment(exterior_id{6}, segment_from_id{edge_id{12}}, segment_to_id{edge_id{13}})),
         .expected = true},
        {.name = "segment_from_a_member_is_no_meeting",
         .event = make_member_split(
             strike_instigator_number{9},
             make_square_segment(exterior_id{6}, segment_from_id{edge_id{10}}, segment_to_id{edge_id{11}})),
         .expected = false},
        {.name = "segment_to_a_member_is_no_meeting",
         .event = make_member_split(
             strike_instigator_number{9},
             make_square_segment(exterior_id{6}, segment_from_id{edge_id{11}}, segment_to_id{edge_id{10}})),
         .expected = false},
        {.name = "instigator_off_the_merge_is_no_meeting",
         .event = make_member_split(
             strike_instigator_number{11},
             make_square_segment(exterior_id{6}, segment_from_id{edge_id{12}}, segment_to_id{edge_id{13}})),
         .expected = false},
        {.name = "merge_event_is_no_meeting", .event = make_struck_merge_event(), .expected = false}};
    for (meeting_row const& row : rows)
    {
        add_test("skeleton.solve_stages.third_fronts.meets." + row.name, [row] { check_meeting(row); });
    }
}

// Decisions 13 and 14 on the holed state: outer ring 8 to 11, whose bisector 8 + k has clockwise wall k, and the hole's
// ring 12 to 15. The merge of 9 and 10 is one run whose one gap, walls 2 and 0, goes (0, -1): it faces wall 6, whose
// normal is (0, 1), and wall 4's normal is (0, -1).
void add_find_third_front_rows()
{
    wavefront_segment const on_six =
        make_square_segment(exterior_id{6}, segment_from_id{edge_id{12}}, segment_to_id{edge_id{13}});
    wavefront_segment const later_on_six =
        make_square_segment(exterior_id{6}, segment_from_id{edge_id{14}}, segment_to_id{edge_id{15}});
    wavefront_segment const on_four =
        make_square_segment(exterior_id{4}, segment_from_id{edge_id{12}}, segment_to_id{edge_id{13}});
    third_front_cut const run_cut{
        .gaps = {make_hand_merge_gap(gap_last_number{10}, gap_first_number{9}, clockwise_parent_number{2},
                                     widdershins_parent_number{0})},
        .facing = facing_gap{0},
        .segment = on_six};
    std::vector<third_front_row> const rows{
        {.name = "no_split_meeting_the_merge_is_no_third_front",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_struck_merge_event(), make_member_split(strike_instigator_number{11}, on_six),
                    make_member_split(
                        strike_instigator_number{9},
                        make_square_segment(exterior_id{6}, segment_from_id{edge_id{10}}, segment_to_id{edge_id{11}}))},
         .accepted = {},
         .expected = std::nullopt},
        {.name = "one_split_facing_gives_the_cut",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_struck_merge_event(), make_member_split(strike_instigator_number{9}, on_six)},
         .accepted = {},
         .expected = expected_third_front{.instigators = {9}, .cut = run_cut}},
        {.name = "splits_by_edge_ids_and_the_segment_is_the_first_splits",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_member_split(strike_instigator_number{10}, later_on_six),
                    make_member_split(strike_instigator_number{9}, on_six)},
         .accepted = {},
         .expected = expected_third_front{.instigators = {9, 10}, .cut = run_cut}},
        {.name = "splits_on_two_walls_leave_no_cut",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_member_split(strike_instigator_number{10}, on_four),
                    make_member_split(strike_instigator_number{9}, on_six)},
         .accepted = {},
         .expected = expected_third_front{.instigators = {9, 10}, .cut = std::nullopt}},
        // The one gap goes (0, -1), away from wall 4, whose normal is (0, -1), so it is clear.
        {.name = "splits_on_one_wall_that_no_gap_faces_leave_no_cut",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_member_split(strike_instigator_number{9}, on_four)},
         .accepted = {},
         .expected = expected_third_front{.instigators = {9}, .cut = std::nullopt}},
        // Read as a run, the whole ring's one gap, walls 3 and 3, goes (0, 1) and would face wall 4.
        {.name = "ring_placement_that_is_its_whole_ring_leaves_no_cut",
         .merge = merge_edge_numbers{{8, 9, 10, 11}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_member_split(strike_instigator_number{9}, on_four)},
         .accepted = {},
         .expected = expected_third_front{.instigators = {9}, .cut = std::nullopt}},
        // Over the unaccepted member 9 alone the run would be 9's, with the gap of walls 1 and 0.
        {.name = "runs_are_read_over_every_member_accepted_or_not",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_member_split(strike_instigator_number{9}, on_six)},
         .accepted = {10},
         .expected = expected_third_front{.instigators = {9}, .cut = run_cut}},
        // The runs' gaps are walls 2 and 4, going (-1, -1), and walls 5 and 0, going (1, 0); wall 2's normal is
        // (-1, 0), so the second faces.
        {.name = "placement_across_rings_reads_its_two_runs",
         .merge = merge_edge_numbers{{9, 10, 13}},
         .placement = cross_ring_runs{merge_run{make_edge_ids({9, 10})}, merge_run{make_edge_ids({13})}},
         .events = {make_member_split(
             strike_instigator_number{13},
             make_square_segment(exterior_id{2}, segment_from_id{edge_id{11}}, segment_to_id{edge_id{8}}))},
         .accepted = {},
         .expected = expected_third_front{
             .instigators = {13},
             .cut = third_front_cut{
                 .gaps = {make_hand_merge_gap(gap_last_number{10}, gap_first_number{13}, clockwise_parent_number{2},
                                              widdershins_parent_number{4}),
                          make_hand_merge_gap(gap_last_number{13}, gap_first_number{9}, clockwise_parent_number{5},
                                              widdershins_parent_number{0})},
                 .facing = facing_gap{1},
                 .segment =
                     make_square_segment(exterior_id{2}, segment_from_id{edge_id{11}}, segment_to_id{edge_id{8}})}}}};
    for (third_front_row const& row : rows)
    {
        add_test("skeleton.solve_stages.third_fronts.find." + row.name, [row] { check_find_third_front(row); });
    }
}

void check_meeting(meeting_row const& row)
{
    EXPECT_EQ(skeleton_solver::detail::meets_third_front(row.event, make_origin_merge({9, 10})), row.expected);
}

void check_find_third_front(third_front_row const& row)
{
    solver_state state = make_linked_holed_state();
    for (int const id : row.accepted)
    {
        accept_hand_edge(state, edge_id{id});
    }
    expect_third_front(
        skeleton_solver::detail::find_third_front(state, make_origin_merge(row.merge.value), row.placement, row.events),
        row.expected);
}

collision_event make_member_split(strike_instigator_number instigator, wavefront_segment segment)
{
    return make_split_event({.event = {.instigator = hand_instigator{instigator.value},
                                       .target = hand_target{segment.wall.value},
                                       .type = collision_type::interior_against_exterior},
                             .segment = segment});
}

collision_event make_struck_merge_event()
{
    return make_split_event(
        {.event = {.instigator = hand_instigator{9}, .target = hand_target{10}, .type = collision_type::interior_pair},
         .segment = make_square_segment(exterior_id{6}, segment_from_id{edge_id{12}}, segment_to_id{edge_id{13}})});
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
}
