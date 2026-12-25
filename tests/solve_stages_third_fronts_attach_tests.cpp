#include "collision_event.h"
#include "layer_links.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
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

#include <optional>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::facing_gap;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::third_front_cut;
using skeleton_solver::detail::wavefront_ring;
using skeleton_solver::detail::wavefront_segment;
using skeleton_solver::detail::whole_merge;

void check_attach_each_merge_takes_its_own_meeting();
void check_attach_across_rings_reads_its_two_runs();
void check_attach_refused_meeting_has_no_cut();
void check_attach_no_event_leaves_no_meeting();
void check_find_whole_events_attaches_none();
void check_attach_reads_before_anything_resolves();

void add_third_front_attach_rows()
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

// The second merge's split comes first, so that neither meeting is read by position: 14 and 15's gap of walls 7 and 5,
// antiparallel, goes along 7, (0, -1), and faces wall 3, whose normal is (0, 1).
void check_attach_each_merge_takes_its_own_meeting()
{
    solver_state const state = make_linked_holed_state();
    std::vector<whole_merge> merges{
        make_whole_on_outer_ring(std::nullopt),
        make_ring_merge(merge_edge_numbers{{14, 15}}, ring_numbers{{12, 13, 14, 15}}, std::nullopt)};
    wavefront_segment const on_three =
        make_square_segment(exterior_id{3}, segment_from_id{edge_id{8}}, segment_to_id{edge_id{9}});
    std::vector<collision_event> const events{make_member_split(hand_instigator{14}, on_three),
                                              make_member_split(hand_instigator{9}, make_segment_on_wall_six())};
    skeleton_solver::detail::attach_third_fronts(state, merges, events);
    expect_third_front(merges[0].meeting, expected_third_front{.instigators = {9}, .cut = make_cut_on_outer_ring()});
    expect_third_front(merges[1].meeting,
                       expected_third_front{
                           .instigators = {14},
                           .cut = third_front_cut{
                               .gaps = {make_hand_merge_gap(gap_last_number{15}, gap_first_number{14},
                                                            clockwise_parent_number{7}, widdershins_parent_number{5})},
                               .facing = facing_gap{0},
                               .segment = on_three}});
}

void check_attach_across_rings_reads_its_two_runs()
{
    solver_state const state = make_linked_holed_state();
    std::vector<whole_merge> merges{make_whole_across(std::nullopt)};
    std::vector<collision_event> const events{make_member_split(hand_instigator{13}, make_segment_on_wall_two())};
    skeleton_solver::detail::attach_third_fronts(state, merges, events);
    expect_third_front(merges[0].meeting, expected_third_front{.instigators = {13}, .cut = make_cut_across()});
}

// Decision 17 reads a meeting that stays refused, so it is attached with no cut rather than dropped.
void check_attach_refused_meeting_has_no_cut()
{
    solver_state const state = make_linked_holed_state();
    std::vector<whole_merge> merges{make_whole_on_outer_ring(std::nullopt)};
    std::vector<collision_event> const events{
        make_member_split(hand_instigator{10}, make_square_segment(exterior_id{4}, segment_from_id{edge_id{12}},
                                                                   segment_to_id{edge_id{13}})),
        make_member_split(hand_instigator{9}, make_segment_on_wall_six())};
    skeleton_solver::detail::attach_third_fronts(state, merges, events);
    expect_third_front(merges[0].meeting, expected_third_front{.instigators = {9, 10}, .cut = std::nullopt});
}

void check_attach_no_event_leaves_no_meeting()
{
    solver_state const state = make_linked_holed_state();
    std::vector<whole_merge> merges{make_whole_on_outer_ring(std::nullopt), make_whole_across(std::nullopt)};
    std::vector<collision_event> const events;
    skeleton_solver::detail::attach_third_fronts(state, merges, events);
    EXPECT_FALSE(merges[0].meeting.has_value());
    EXPECT_FALSE(merges[1].meeting.has_value());
}

// Decision 13: finding the merges attaches nothing, even on several rings with a split that meets one, and the
// attaching is a step of its own, which reads the placement that was found.
void check_find_whole_events_attaches_none()
{
    solver_state const state = make_linked_holed_state();
    std::vector<wavefront_ring> const rings =
        make_rings({ring_numbers{{8, 9, 10, 11}}, ring_numbers{{12, 13, 14, 15}}});
    std::vector<collision_event> events =
        make_hand_events({{.distance{1}, .position = point(0, 0), .instigator{9}, .target{10}},
                          {.distance{1}, .position = point(0, 0), .instigator{10}, .target{13}}});
    events.push_back(make_member_split(hand_instigator{13}, make_segment_on_wall_two()));
    whole_result const result = skeleton_solver::detail::find_whole_events(state, rings, events);
    std::optional<whole_verdict> verdict = expect_some(result);
    if (!verdict.has_value())
    {
        return;
    }
    whole_verdict& whole = *verdict;
    if (!whole.has_value())
    {
        ADD_FAILURE() << "no merges where the events were whole";
        return;
    }
    ASSERT_EQ(whole->size(), 1U);
    EXPECT_FALSE(whole->front().meeting.has_value());
    skeleton_solver::detail::attach_third_fronts(state, *whole, events);
    expect_third_front(whole->front().meeting, expected_third_front{.instigators = {13}, .cut = make_cut_across()});
}

// Decision 13: the arrivals are accepted after the reading, as resolving a merge accepts them, and the cut bears as it
// was read, where reading it again over the unaccepted members alone would find no run.
void check_attach_reads_before_anything_resolves()
{
    solver_state state = make_linked_holed_state();
    std::vector<whole_merge> merges{make_whole_across(std::nullopt)};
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
}
