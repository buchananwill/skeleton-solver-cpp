#include "coincident_events.h"
#include "collision_event.h"
#include "cross_ring_runs.h"
#include "geometry_roles.h"
#include "layer_links.h"
#include "merge_types.h"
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
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::coincident_merge;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::cross_ring_runs;
using skeleton_solver::detail::facing_gap;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::merge_gap;
using skeleton_solver::detail::merge_placement;
using skeleton_solver::detail::merge_run;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::third_front;
using skeleton_solver::detail::third_front_cut;
using skeleton_solver::detail::wavefront_segment;

using gap_numbers = std::array<int, 4>;     // last arrival, first departure, clockwise wall, widdershins wall
using segment_numbers = std::array<int, 3>; // wall, from, to

struct meeting_row
{
    std::string name;
    collision_event event;
    bool expected{false};
};

struct facing_row
{
    std::string name;
    solver_state state;
    std::vector<merge_gap> gaps;
    exterior_id wall;
    std::optional<int> expected; // the facing gap's index; absent where the meeting stays refused
};

struct numbered_cut
{
    std::vector<gap_numbers> gaps;
    int facing{0};
    segment_numbers segment{};
};

struct numbered_third_front
{
    std::vector<int> instigators; // of the splits, in their order
    std::optional<numbered_cut> cut;
};

struct third_front_row
{
    std::string name;
    merge_edge_numbers merge;
    merge_placement placement;
    std::vector<collision_event> events;
    std::vector<int> accepted;
    std::optional<numbered_third_front> expected; // absent where no event meets the merge
};

void add_meeting_rows();
void add_facing_rows();
void add_facing_bar_rows();
void add_find_third_front_rows();
void check_meeting(meeting_row const& row);
void check_facing(facing_row const& row);
void check_find_third_front(third_front_row const& row);
void check_bear_merge_on_wall_bears_the_clear_gaps_then_cuts_at_the_merge();
[[nodiscard]] merge_gap make_hand_gap(gap_last_number last, gap_first_number first,
                                      clockwise_parent_number clockwise_wall,
                                      widdershins_parent_number widdershins_wall);
// A gap whose walls alone are read: its arrivals are the holed state's bisector 8.
[[nodiscard]] merge_gap make_walls_gap(clockwise_parent_number clockwise_wall,
                                       widdershins_parent_number widdershins_wall);
[[nodiscard]] wavefront_segment make_hand_segment(exterior_id wall, strike_from_number from, strike_to_number to);
[[nodiscard]] collision_event make_hand_split(strike_instigator_number instigator, wavefront_segment segment);
// A merge event of 9 and 10, whose struck segment is set to one that a split by 9 would meet.
[[nodiscard]] collision_event make_struck_merge_event();
// The holed boundary's walls with a weight for each wall; no bisector is added.
[[nodiscard]] solver_state make_weighted_holed_state(std::vector<double> weights);
// Wall 0 of weight 2 and wall 3's basis (1, -1) / sqrt(2), so its normal is (-1, -1) / sqrt(2).
[[nodiscard]] solver_state make_diagonal_wall_state();
// Wall 5's basis NaN.
[[nodiscard]] solver_state make_nan_wall_state();
// The bar rows' state: the resolution 2^-30, whose square vanishes beside 1, and wall 3's basis (x, 1), so that the
// cosine of the gap direction (0, -1) against wall 3 is x exactly.
[[nodiscard]] solver_state make_bar_state(double x);
[[nodiscard]] std::optional<int> number_facing(std::optional<facing_gap> found);
[[nodiscard]] std::optional<numbered_third_front> number_third_front(std::optional<third_front> const& found);
[[nodiscard]] std::optional<numbered_cut> number_cut(std::optional<third_front_cut> const& cut);
void expect_third_front(std::optional<numbered_third_front> const& actual,
                        std::optional<numbered_third_front> const& expected);

void add_third_front_rows()
{
    add_meeting_rows();
    add_facing_rows();
    add_facing_bar_rows();
    add_find_third_front_rows();
    add_test("skeleton.solve_stages.third_fronts.bear.clear_gaps_first_then_the_cut_at_the_merges_position",
             check_bear_merge_on_wall_bears_the_clear_gaps_then_cuts_at_the_merge);
}

// Decision 13, on the merge of 9 and 10: a split meets it where its instigator is a member and neither end of its
// struck segment is.
void add_meeting_rows()
{
    std::vector<meeting_row> const rows{
        {.name = "member_strikes_a_segment_off_the_merge",
         .event = make_hand_split(strike_instigator_number{9},
                                  make_hand_segment(exterior_id{6}, strike_from_number{12}, strike_to_number{13})),
         .expected = true},
        {.name = "segment_from_a_member_is_no_meeting",
         .event = make_hand_split(strike_instigator_number{9},
                                  make_hand_segment(exterior_id{6}, strike_from_number{10}, strike_to_number{11})),
         .expected = false},
        {.name = "segment_to_a_member_is_no_meeting",
         .event = make_hand_split(strike_instigator_number{9},
                                  make_hand_segment(exterior_id{6}, strike_from_number{11}, strike_to_number{10})),
         .expected = false},
        {.name = "instigator_off_the_merge_is_no_meeting",
         .event = make_hand_split(strike_instigator_number{11},
                                  make_hand_segment(exterior_id{6}, strike_from_number{12}, strike_to_number{13})),
         .expected = false},
        {.name = "merge_event_is_no_meeting", .event = make_struck_merge_event(), .expected = false}};
    for (meeting_row const& row : rows)
    {
        add_test("skeleton.solve_stages.third_fronts.meets." + row.name, [row] { check_meeting(row); });
    }
}

// Decisions 15 and 16 on the holed boundary, against wall 3, whose normal is (0, 1). Walls 1 and 4 run (1, 0), so
// their gap goes (0, -1) and faces; 5 and 7 are antiparallel, so theirs goes along 5, (0, 1), and is clear; 4 and 6
// are antiparallel along (1, 0), so theirs grazes; 0 and 1 take Cramer's (1, -1), which faces. Decision 16's worked
// gaps on E' are the first row: its two holes' bottoms stand as the hole's bottom, 4, with the outline's top, 1, which
// runs the same way, and the right wall of one hole with the left of the other as the hole's right, 5, and left, 7.
void add_facing_rows()
{
    solver_state const holed = make_linked_holed_state();
    solver_state const heavy_four = make_weighted_holed_state({1, 1, 1, 1, 2, 1, 1, 1});
    merge_gap const facing = make_walls_gap(clockwise_parent_number{4}, widdershins_parent_number{1});
    merge_gap const clear = make_walls_gap(clockwise_parent_number{5}, widdershins_parent_number{7});
    merge_gap const grazing = make_walls_gap(clockwise_parent_number{4}, widdershins_parent_number{6});
    merge_gap const kernel = make_walls_gap(clockwise_parent_number{0}, widdershins_parent_number{1});
    std::vector<facing_row> const rows{
        {.name = "decision_sixteen_worked_gaps",
         .state = holed,
         .gaps = {clear, facing},
         .wall = exterior_id{3},
         .expected = 1},
        {.name = "one_facing_among_clear_gaps",
         .state = holed,
         .gaps = {clear, kernel, clear},
         .wall = exterior_id{3},
         .expected = 1},
        {.name = "none_facing", .state = holed, .gaps = {clear}, .wall = exterior_id{3}, .expected = std::nullopt},
        {.name = "two_facing",
         .state = holed,
         .gaps = {facing, kernel},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "grazing_gap_refuses_at_once",
         .state = holed,
         .gaps = {grazing, facing},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "grazing_gap_after_the_facing_one_refuses",
         .state = holed,
         .gaps = {facing, grazing},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "same_facing_walls_of_unequal_weight_have_no_direction",
         .state = heavy_four,
         .gaps = {facing},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "gap_with_no_direction_refuses_before_a_facing_one",
         .state = heavy_four,
         .gaps = {facing, kernel},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        // Wall 0 of weight 2 gives (2, -1), which faces the normal (-1, -1) / sqrt(2); weights swapped, (1, -2) is
        // clear.
        {.name = "cramers_direction_weighs_each_wall",
         .state = make_diagonal_wall_state(),
         .gaps = {kernel},
         .wall = exterior_id{3},
         .expected = 0}};
    for (facing_row const& row : rows)
    {
        add_test("skeleton.solve_stages.third_fronts.facing." + row.name, [row] { check_facing(row); });
    }
}

// The facing cosine at both bars and on NaN. Past the plus bar a gap is clear, so the gap of walls 2 and 7, (-1, 0),
// which faces wall 3 at cosine -1, is the one facing; at the bar the first gap grazes and refuses.
void add_facing_bar_rows()
{
    double const bar = 0x1p-30;
    double const past_bar = 0x1.0000000000001p-30;
    merge_gap const measured = make_walls_gap(clockwise_parent_number{4}, widdershins_parent_number{1});
    merge_gap const facing = make_walls_gap(clockwise_parent_number{2}, widdershins_parent_number{7});
    std::vector<facing_row> const rows{
        {.name = "cosine_at_minus_the_bar_grazes",
         .state = make_bar_state(-bar),
         .gaps = {measured},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "cosine_below_minus_the_bar_faces",
         .state = make_bar_state(-past_bar),
         .gaps = {measured},
         .wall = exterior_id{3},
         .expected = 0},
        {.name = "cosine_at_the_bar_grazes",
         .state = make_bar_state(bar),
         .gaps = {measured, facing},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "cosine_above_the_bar_is_clear",
         .state = make_bar_state(past_bar),
         .gaps = {measured, facing},
         .wall = exterior_id{3},
         .expected = 1},
        // Wall 5's basis is NaN, so the gap of 5 and 7 takes a NaN direction through Cramer's branch.
        {.name = "cosine_is_clear_nan",
         .state = make_nan_wall_state(),
         .gaps = {make_walls_gap(clockwise_parent_number{5}, widdershins_parent_number{7}),
                  make_walls_gap(clockwise_parent_number{4}, widdershins_parent_number{1})},
         .wall = exterior_id{3},
         .expected = 1}};
    for (facing_row const& row : rows)
    {
        add_test("skeleton.solve_stages.third_fronts.facing." + row.name, [row] { check_facing(row); });
    }
}

// Decisions 13 and 14 on the holed state: outer ring 8 to 11, whose bisector 8 + k has clockwise wall k, and the hole's
// ring 12 to 15. The merge of 9 and 10 is one run whose one gap, walls 2 and 0, goes (0, -1): it faces wall 6, whose
// normal is (0, 1), and wall 4's normal is (0, -1).
void add_find_third_front_rows()
{
    wavefront_segment const on_six = make_hand_segment(exterior_id{6}, strike_from_number{12}, strike_to_number{13});
    wavefront_segment const later_on_six =
        make_hand_segment(exterior_id{6}, strike_from_number{14}, strike_to_number{15});
    wavefront_segment const on_four = make_hand_segment(exterior_id{4}, strike_from_number{12}, strike_to_number{13});
    numbered_cut const run_cut{.gaps = {{10, 9, 2, 0}}, .facing = 0, .segment = {6, 12, 13}};
    std::vector<third_front_row> const rows{
        {.name = "no_split_meeting_the_merge_is_no_third_front",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_struck_merge_event(), make_hand_split(strike_instigator_number{11}, on_six),
                    make_hand_split(strike_instigator_number{9},
                                    make_hand_segment(exterior_id{6}, strike_from_number{10}, strike_to_number{11}))},
         .accepted = {},
         .expected = std::nullopt},
        {.name = "one_split_facing_gives_the_cut",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_struck_merge_event(), make_hand_split(strike_instigator_number{9}, on_six)},
         .accepted = {},
         .expected = numbered_third_front{.instigators = {9}, .cut = run_cut}},
        {.name = "splits_by_edge_ids_and_the_segment_is_the_first_splits",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_hand_split(strike_instigator_number{10}, later_on_six),
                    make_hand_split(strike_instigator_number{9}, on_six)},
         .accepted = {},
         .expected = numbered_third_front{.instigators = {9, 10}, .cut = run_cut}},
        {.name = "splits_on_two_walls_leave_no_cut",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_hand_split(strike_instigator_number{10}, on_four),
                    make_hand_split(strike_instigator_number{9}, on_six)},
         .accepted = {},
         .expected = numbered_third_front{.instigators = {9, 10}, .cut = std::nullopt}},
        // Read as a run, the whole ring's one gap, walls 3 and 3, goes (0, 1) and would face wall 4.
        {.name = "ring_placement_that_is_its_whole_ring_leaves_no_cut",
         .merge = merge_edge_numbers{{8, 9, 10, 11}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_hand_split(strike_instigator_number{9}, on_four)},
         .accepted = {},
         .expected = numbered_third_front{.instigators = {9}, .cut = std::nullopt}},
        // Over the unaccepted member 9 alone the run would be 9's, with the gap of walls 1 and 0.
        {.name = "runs_are_read_over_every_member_accepted_or_not",
         .merge = merge_edge_numbers{{9, 10}},
         .placement = make_ring(ring_numbers{{8, 9, 10, 11}}),
         .events = {make_hand_split(strike_instigator_number{9}, on_six)},
         .accepted = {10},
         .expected = numbered_third_front{.instigators = {9}, .cut = run_cut}},
        // The runs' gaps are walls 2 and 4, going (-1, -1), and walls 5 and 0, going (1, 0); wall 2's normal is
        // (-1, 0), so the second faces.
        {.name = "placement_across_rings_reads_its_two_runs",
         .merge = merge_edge_numbers{{9, 10, 13}},
         .placement = cross_ring_runs{merge_run{make_edge_ids({9, 10})}, merge_run{make_edge_ids({13})}},
         .events = {make_hand_split(strike_instigator_number{13},
                                    make_hand_segment(exterior_id{2}, strike_from_number{11}, strike_to_number{8}))},
         .accepted = {},
         .expected = numbered_third_front{
             .instigators = {13},
             .cut = numbered_cut{.gaps = {{10, 13, 2, 4}, {13, 9, 5, 0}}, .facing = 1, .segment = {2, 11, 8}}}}};
    for (third_front_row const& row : rows)
    {
        add_test("skeleton.solve_stages.third_fronts.find." + row.name, [row] { check_find_third_front(row); });
    }
}

void check_meeting(meeting_row const& row)
{
    EXPECT_EQ(skeleton_solver::detail::meets_third_front(row.event, make_origin_merge({9, 10})), row.expected);
}

void check_facing(facing_row const& row)
{
    EXPECT_EQ(number_facing(skeleton_solver::detail::find_facing_gap(row.state, row.gaps, row.wall)), row.expected);
}

void check_find_third_front(third_front_row const& row)
{
    solver_state state = make_linked_holed_state();
    for (int const id : row.accepted)
    {
        accept_hand_edge(state, edge_id{id});
    }
    std::optional<third_front> const found =
        skeleton_solver::detail::find_third_front(state, make_origin_merge(row.merge.value), row.placement, row.events);
    expect_third_front(number_third_front(found), row.expected);
}

// Decision 19 on the six ring, 4 to 9: the runs 7 and 5 give the facing gap {7, 5, walls 3 and 0} and the clear gap
// {5, 7, walls 1 and 2}. The clear gap is borne first though it comes second, then the cut of wall 1's segment from 8
// to 9: towards the clockwise side from the piece's `from`, 8, to 7's clockwise neighbour, 8, and towards the
// widdershins side from 5's widdershins neighbour, 4, to the piece's end, 9. The cut lies at the merge's position,
// (1, 0.5), and not at node 2's, (2, 2).
void check_bear_merge_on_wall_bears_the_clear_gaps_then_cuts_at_the_merge()
{
    solver_state state = make_linked_six_ring_state();
    layer_links layer;
    third_front_cut const cut{.gaps = {make_hand_gap(gap_last_number{7}, gap_first_number{5},
                                                     clockwise_parent_number{3}, widdershins_parent_number{0}),
                                       make_hand_gap(gap_last_number{5}, gap_first_number{7},
                                                     clockwise_parent_number{1}, widdershins_parent_number{2})},
                              .facing = facing_gap{0},
                              .segment = make_hand_segment(exterior_id{1}, strike_from_number{8}, strike_to_number{9})};
    std::vector<birth_token> const born = skeleton_solver::detail::bear_merge_on_wall(
        state, layer, cut,
        skeleton_solver::detail::wall_meeting{.position = skeleton_solver::detail::merge_position{point(1.0, 0.5)},
                                              .source = node_id{2}});
    expect_births(layer, born,
                  {{.clockwise_parent = clockwise_parent_number{1},
                    .widdershins_parent = widdershins_parent_number{2},
                    .clockwise = clockwise_number{6},
                    .widdershins = widdershins_number{6},
                    .source = 2},
                   {.clockwise_parent = clockwise_parent_number{3},
                    .widdershins_parent = widdershins_parent_number{1},
                    .clockwise = clockwise_number{8},
                    .widdershins = widdershins_number{8},
                    .source = 2},
                   {.clockwise_parent = clockwise_parent_number{1},
                    .widdershins_parent = widdershins_parent_number{0},
                    .clockwise = clockwise_number{9},
                    .widdershins = widdershins_number{4},
                    .source = 2}});
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{5, 0}, {7, 1}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{5, 2}, {7, 0}}));
    expect_division(layer, birth_token{1},
                    skeleton_solver::detail::division{
                        .wall = exterior_id{1}, .position = point(1.0, 0.5), .after = birth_token{2}});
}

merge_gap make_hand_gap(gap_last_number last, gap_first_number first, clockwise_parent_number clockwise_wall,
                        widdershins_parent_number widdershins_wall)
{
    return merge_gap{.last_arrival = skeleton_solver::detail::last_arrival_id{edge_id{last.value}},
                     .first_departure = skeleton_solver::detail::first_departure_id{edge_id{first.value}},
                     .clockwise_wall = skeleton_solver::clockwise_parent_id{edge_id{clockwise_wall.value}},
                     .widdershins_wall = skeleton_solver::widdershins_parent_id{edge_id{widdershins_wall.value}}};
}

merge_gap make_walls_gap(clockwise_parent_number clockwise_wall, widdershins_parent_number widdershins_wall)
{
    return make_hand_gap(gap_last_number{8}, gap_first_number{8}, clockwise_wall, widdershins_wall);
}

wavefront_segment make_hand_segment(exterior_id wall, strike_from_number from, strike_to_number to)
{
    return wavefront_segment{.wall = wall,
                             .from = skeleton_solver::detail::segment_from_id{edge_id{from.value}},
                             .to = skeleton_solver::detail::segment_to_id{edge_id{to.value}}};
}

collision_event make_hand_split(strike_instigator_number instigator, wavefront_segment segment)
{
    return collision_event{
        .arrival = {},
        .position = point(0, 0),
        .edges = {.instigator = skeleton_solver::detail::instigator_id{edge_id{instigator.value}},
                  .target = skeleton_solver::detail::collision_target_id{edge_id{segment.wall.value}}},
        .intersection = {},
        .type = collision_type::interior_against_exterior,
        .struck_segment = segment};
}

collision_event make_struck_merge_event()
{
    return collision_event{.arrival = {},
                           .position = point(0, 0),
                           .edges = {.instigator = skeleton_solver::detail::instigator_id{edge_id{9}},
                                     .target = skeleton_solver::detail::collision_target_id{edge_id{10}}},
                           .intersection = {},
                           .type = collision_type::interior_pair,
                           .struck_segment =
                               make_hand_segment(exterior_id{6}, strike_from_number{12}, strike_to_number{13})};
}

solver_state make_weighted_holed_state(std::vector<double> weights)
{
    std::vector<vector2> vertices = make_holed_square_outline();
    std::ranges::copy(make_square_hole(), std::back_inserter(vertices));
    return skeleton_solver::detail::make_solver_state(make_boundary(
        std::move(vertices), {{.start = exterior_id{0}, .count = 4}, {.start = exterior_id{4}, .count = 4}},
        std::move(weights)));
}

solver_state make_diagonal_wall_state()
{
    solver_state state = make_weighted_holed_state({2, 1, 1, 1, 1, 1, 1, 1});
    state.graph =
        make_scene_with_wall_basis(std::move(state.graph), exterior_id{3}, point(diagonal_unit, -diagonal_unit));
    return state;
}

solver_state make_nan_wall_state()
{
    solver_state state = make_linked_holed_state();
    state.graph = make_scene_with_wall_basis(std::move(state.graph), exterior_id{5}, point(not_a_number, not_a_number));
    return state;
}

solver_state make_bar_state(double x)
{
    solver_state state = make_linked_holed_state();
    state.graph = make_scene_with_wall_basis(std::move(state.graph), exterior_id{3}, point(x, 1));
    state.tolerances.resolution = skeleton_solver::detail::sine_bar{0x1p-30};
    return state;
}

std::optional<int> number_facing(std::optional<facing_gap> found)
{
    return found.has_value() ? std::optional<int>{found->value} : std::nullopt;
}

std::optional<numbered_third_front> number_third_front(std::optional<third_front> const& found)
{
    if (!found.has_value())
    {
        return std::nullopt;
    }
    std::vector<int> instigators;
    std::ranges::transform(found->splits, std::back_inserter(instigators),
                           [](collision_event const& split) { return split.edges.instigator.value.value; });
    return numbered_third_front{.instigators = std::move(instigators), .cut = number_cut(found->cut)};
}

std::optional<numbered_cut> number_cut(std::optional<third_front_cut> const& cut)
{
    if (!cut.has_value())
    {
        return std::nullopt;
    }
    std::vector<gap_numbers> gaps;
    std::ranges::transform(cut->gaps, std::back_inserter(gaps), [](merge_gap gap) {
        return gap_numbers{gap.last_arrival.value.value, gap.first_departure.value.value,
                           gap.clockwise_wall.value.value, gap.widdershins_wall.value.value};
    });
    return numbered_cut{
        .gaps = std::move(gaps),
        .facing = cut->facing.value,
        .segment = {cut->segment.wall.value, cut->segment.from.value.value, cut->segment.to.value.value}};
}

void expect_third_front(std::optional<numbered_third_front> const& actual,
                        std::optional<numbered_third_front> const& expected)
{
    ASSERT_EQ(actual.has_value(), expected.has_value()) << "whether a third front was found";
    if (!actual.has_value() || !expected.has_value())
    {
        return;
    }
    EXPECT_EQ(actual->instigators, expected->instigators);
    ASSERT_EQ(actual->cut.has_value(), expected->cut.has_value()) << "whether the meeting has a cut";
    if (!actual->cut.has_value() || !expected->cut.has_value())
    {
        return;
    }
    EXPECT_EQ(actual->cut->gaps, expected->cut->gaps);
    EXPECT_EQ(actual->cut->facing, expected->cut->facing);
    EXPECT_EQ(actual->cut->segment, expected->cut->segment);
}
}
