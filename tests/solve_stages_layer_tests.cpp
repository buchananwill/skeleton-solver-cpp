#include "bisection.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "solve_stages_birth_states.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_driver_states.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "solver_state.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// handle_layer (events 63 to 65, 81; node 8 3, 5, 9 and 13). Some rows plant their events in the memo, which the
// gathering reads for a convex instigator, so that the square's walls and ring stand under events its geometry does not
// make.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::bisection;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_result;

using layer_result = step_result<std::vector<step_input>>;

// The positions are ray intersections, so they carry the rounding of a few operations on coordinates below 10.
inline constexpr double intersection_tolerance = 1e-12;

// A step that fails with the state's graph, acceptance and diagnostics as they were.
struct layer_failure_row
{
    std::string name;
    solver_state state;
    member_numbers members;
    step_failure_kind failure;
};

void check_square_is_solved_as_one_layer();
void check_events_are_windowed_merged_in_order_then_born();
void check_refused_window_is_narrowed_to_its_earliest_moment();
void check_never_whole_is_resolved_pairwise();
void check_split_is_resolved_once_and_divides_the_ring();
void check_splits_are_resolved_in_edge_id_order();
void check_splits_within_the_floor_share_their_medoid();
void check_merges_are_resolved_before_splits();
void check_closure_ends_the_step();
void check_completion_becomes_the_layer();
void check_merge_of_one_unaccepted_arrival_bears_nothing();
void check_empty_window_beside_events_climbs_no_ladder();
void check_accepted_parent_birth_is_returned();
void check_third_front_is_not_read_on_one_ring();
void check_split_meeting_a_third_front_on_one_ring_is_resolved();
void check_several_rings_without_a_final_event_fail();
void check_split_across_rings_joins_them();
void check_split_divides_a_ring_round_a_hole();
void check_layer_failure(layer_failure_row const& row);
[[nodiscard]] std::vector<layer_failure_row> make_layer_failure_rows();
[[nodiscard]] solver_state make_initialised_square_state();
// Clockwise from (width, 2), so that bisectors 4 and 5 meet at the right end and 6 and 7 at the left.
[[nodiscard]] solver_state make_rectangle_state(double width);
[[nodiscard]] solver_state make_diverging_square_state();
[[nodiscard]] solver_state make_completion_state();
// The members are one ring in the order given, as the links of every state here have them.
[[nodiscard]] layer_result handle_one_ring(solver_state& state, member_numbers const& members);
void expect_children(layer_result const& result, id_lists const& expected);
void expect_position(solver_state const& state, node_id at, vector2 expected);
// Each member ends at `at` and is accepted, or where `at` is absent goes on unaccepted.
void expect_member_ends(solver_state const& state, member_numbers const& members, std::optional<node_id> at);
void expect_bisector(solver_state const& state, edge_id id, bisection expected);

void add_layer_rows()
{
    add_test("skeleton.solve_stages.layer.square_is_solved_as_one_layer", check_square_is_solved_as_one_layer);
    add_test("skeleton.solve_stages.layer.events_are_windowed_merged_in_order_then_born",
             check_events_are_windowed_merged_in_order_then_born);
    add_test("skeleton.solve_stages.layer.refused_window_is_narrowed_to_its_earliest_moment",
             check_refused_window_is_narrowed_to_its_earliest_moment);
    add_test("skeleton.solve_stages.layer.never_whole_is_resolved_pairwise", check_never_whole_is_resolved_pairwise);
    add_test("skeleton.solve_stages.layer.split_is_resolved_once_and_divides_the_ring",
             check_split_is_resolved_once_and_divides_the_ring);
    add_test("skeleton.solve_stages.layer.splits_are_resolved_in_edge_id_order",
             check_splits_are_resolved_in_edge_id_order);
    add_test("skeleton.solve_stages.layer.splits_within_the_floor_share_their_medoid",
             check_splits_within_the_floor_share_their_medoid);
    add_test("skeleton.solve_stages.layer.merges_are_resolved_before_splits", check_merges_are_resolved_before_splits);
    add_test("skeleton.solve_stages.layer.closure_ends_the_step", check_closure_ends_the_step);
    add_test("skeleton.solve_stages.layer.completion_becomes_the_layer", check_completion_becomes_the_layer);
    add_test("skeleton.solve_stages.layer.merge_of_one_unaccepted_arrival_bears_nothing",
             check_merge_of_one_unaccepted_arrival_bears_nothing);
    add_test("skeleton.solve_stages.layer.empty_window_beside_events_climbs_no_ladder",
             check_empty_window_beside_events_climbs_no_ladder);
    add_test("skeleton.solve_stages.layer.accepted_parent_birth_is_returned", check_accepted_parent_birth_is_returned);
    add_test("skeleton.solve_stages.layer.third_front_is_not_read_on_one_ring",
             check_third_front_is_not_read_on_one_ring);
    add_test("skeleton.solve_stages.layer.split_meeting_a_third_front_on_one_ring_is_resolved",
             check_split_meeting_a_third_front_on_one_ring_is_resolved);
    add_test("skeleton.solve_stages.layer.several_rings_without_a_final_event_fail",
             check_several_rings_without_a_final_event_fail);
    add_test("skeleton.solve_stages.layer.split_across_rings_joins_them", check_split_across_rings_joins_them);
    add_test("skeleton.solve_stages.layer.split_divides_a_ring_round_a_hole", check_split_divides_a_ring_round_a_hole);
    for (layer_failure_row const& row : make_layer_failure_rows())
    {
        add_test("skeleton.solve_stages.layer." + row.name, [row] { check_layer_failure(row); });
    }
}

// Every bisector meets at the centre: one merge of the whole ring, which bears nothing and leaves one child of none.
void check_square_is_solved_as_one_layer()
{
    solver_state state = make_initialised_square_state();

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6, 7}});

    expect_children(result, {std::vector<int>{}});
    ASSERT_EQ(state.graph.nodes.size(), 5U);
    expect_position(state, node_id{4}, point(1, 1));
    expect_member_ends(state, member_numbers{{4, 5, 6, 7}}, node_id{4});
    EXPECT_EQ(state.graph.edges.size(), 8U);
}

// Two merges at the offset 1 and no later event: the merge of 4 and 5 is first though it lies to the right.
void check_events_are_windowed_merged_in_order_then_born()
{
    solver_state state = make_rectangle_state(4);

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6, 7}});

    expect_children(result, {{8, 9}});
    ASSERT_EQ(state.graph.nodes.size(), 6U);
    ASSERT_EQ(state.graph.edges.size(), 10U);
    expect_position(state, node_id{4}, point(3, 1));
    expect_position(state, node_id{5}, point(1, 1));
    expect_member_ends(state, member_numbers{{4, 5}}, node_id{4});
    expect_member_ends(state, member_numbers{{6, 7}}, node_id{5});
    expect_bisector(state, edge_id{8},
                    {.clockwise_parent = clockwise_parent_id{edge_id{1}},
                     .widdershins_parent = widdershins_parent_id{edge_id{3}},
                     .source = node_id{4}});
    expect_bisector(state, edge_id{9},
                    {.clockwise_parent = clockwise_parent_id{edge_id{3}},
                     .widdershins_parent = widdershins_parent_id{edge_id{1}},
                     .source = node_id{5}});
    expect_member_ends(state, member_numbers{{8, 9}}, std::nullopt);
}

// The long walls' bisectors meet 7.5e-9 after the ends', inside the held window and at points the floor tells apart,
// so the window's merges share edges; its earliest moment alone is whole, and bears the merge of 4 and 5 first.
void check_refused_window_is_narrowed_to_its_earliest_moment()
{
    double const width = 2 + 1.5e-8;
    solver_state state = make_rectangle_state(width);
    state.tolerances.floor = skeleton_solver::perceptual_floor_length{1e-12};
    state.tolerances.lane = skeleton_solver::detail::coaxiality_floor_length{1e-12};

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6, 7}});

    expect_children(result, {{8, 9}});
    ASSERT_EQ(state.graph.nodes.size(), 6U);
    expect_position(state, node_id{4}, point(width - 1, 1));
    expect_position(state, node_id{5}, point(1, 1));
    expect_member_ends(state, member_numbers{{4, 5}}, node_id{4});
    expect_member_ends(state, member_numbers{{6, 7}}, node_id{5});
}

// Two meetings of one moment on bisector 5, so no narrowing parts them: taken one by one, the one nearer along 5 first,
// though it is gathered second, and the other finds 5 accepted.
void check_never_whole_is_resolved_pairwise()
{
    solver_state state = make_initialised_square_state();
    plant_merge(state, {.distance{0.5}, .position = point(0.75, 1.25), .instigator{4}, .target{5}});
    plant_merge(state, {.distance{0.5}, .position = point(0.5, 1.5), .instigator{5}, .target{6}});

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6, 7}});

    expect_children(result, {{4, 7, 8}});
    ASSERT_EQ(state.graph.nodes.size(), 5U);
    expect_position(state, node_id{4}, point(0.5, 1.5));
    expect_member_ends(state, member_numbers{{5, 6}}, node_id{4});
    expect_member_ends(state, member_numbers{{4, 7, 8}}, std::nullopt);
    expect_bisector(state, edge_id{8},
                    {.clockwise_parent = clockwise_parent_id{edge_id{2}},
                     .widdershins_parent = widdershins_parent_id{edge_id{0}},
                     .source = node_id{4}});
}

// The notched rectangle's reflex bisector, 10, strikes the bottom wall at the offset 1 / (1 + sqrt(10)). The wall is
// listed twice among the step's parents, so the split is priced twice and the second is void.
void check_split_is_resolved_once_and_divides_the_ring()
{
    solver_state state = make_initialised_state(make_notched_boundary());

    layer_result const result = handle_one_ring(state, member_numbers{{7, 8, 9, 10, 11, 12, 13}});

    expect_children(result, {{11, 12, 13, 14}, {7, 8, 9, 15}});
    ASSERT_EQ(state.graph.nodes.size(), 8U);
    ASSERT_EQ(state.graph.edges.size(), 16U);
    expect_position(state, node_id{7}, point(4, 0.24025307335204218));
    expect_member_ends(state, member_numbers{{10}}, node_id{7});
    expect_member_ends(state, member_numbers{{7, 8, 9, 11, 12, 13}}, std::nullopt);
    expect_bisector(state, edge_id{14},
                    {.clockwise_parent = clockwise_parent_id{edge_id{3}},
                     .widdershins_parent = widdershins_parent_id{edge_id{6}},
                     .source = node_id{7}});
    expect_bisector(state, edge_id{15},
                    {.clockwise_parent = clockwise_parent_id{edge_id{6}},
                     .widdershins_parent = widdershins_parent_id{edge_id{2}},
                     .source = node_id{7}});
}

// The split of 6 is the earlier by 1e-9, inside the window; the split of 4 still makes the first node.
void check_splits_are_resolved_in_edge_id_order()
{
    solver_state state = make_initialised_square_state();
    plant_split(state, {.event = {.distance{0.5},
                                  .position = point(0.5, 0.5),
                                  .instigator{4},
                                  .target{2},
                                  .type = collision_type::interior_against_exterior},
                        .segment = make_square_segment(exterior_id{2}, segment_from_id{edge_id{6}},
                                                       segment_to_id{edge_id{7}})});
    plant_split(state, {.event = {.distance{0.5 - 1e-9},
                                  .position = point(1.5, 1.5),
                                  .instigator{6},
                                  .target{0},
                                  .type = collision_type::interior_against_exterior},
                        .segment = make_square_segment(exterior_id{0}, segment_from_id{edge_id{4}},
                                                       segment_to_id{edge_id{5}})});

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6, 7}});

    EXPECT_FALSE(expect_values(result).empty());
    ASSERT_EQ(state.graph.nodes.size(), 6U);
    expect_position(state, node_id{4}, point(0.5, 0.5));
    expect_position(state, node_id{5}, point(1.5, 1.5));
    expect_member_ends(state, member_numbers{{4}}, node_id{4});
    expect_member_ends(state, member_numbers{{6}}, node_id{5});
}

// The two positions are 2^-21 apart, under the floor: both splits take one of them, the lexicographically first of two
// equally near their centroid, and so make one node.
void check_splits_within_the_floor_share_their_medoid()
{
    solver_state state = make_initialised_square_state();
    plant_split(state, {.event = {.distance{0.5},
                                  .position = point(0.5, 0.5 + 0x1p-21),
                                  .instigator{4},
                                  .target{2},
                                  .type = collision_type::interior_against_exterior},
                        .segment = make_square_segment(exterior_id{2}, segment_from_id{edge_id{6}},
                                                       segment_to_id{edge_id{7}})});
    plant_split(state, {.event = {.distance{0.5},
                                  .position = point(0.5, 0.5),
                                  .instigator{6},
                                  .target{0},
                                  .type = collision_type::interior_against_exterior},
                        .segment = make_square_segment(exterior_id{0}, segment_from_id{edge_id{4}},
                                                       segment_to_id{edge_id{5}})});

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6, 7}});

    EXPECT_FALSE(expect_values(result).empty());
    ASSERT_EQ(state.graph.nodes.size(), 5U);
    expect_same_vector(state.graph.nodes[4].position, point(0.5, 0.5), "the shared node");
    expect_member_ends(state, member_numbers{{4, 6}}, node_id{4});
}

// The split of 7 is the earlier by 1e-9; the merge of 4 and 5 still makes the first node.
void check_merges_are_resolved_before_splits()
{
    solver_state state = make_initialised_square_state();
    plant_merge(state, {.distance{0.5}, .position = point(0.5, 1.5), .instigator{4}, .target{5}});
    plant_split(state, {.event = {.distance{0.5 - 1e-9},
                                  .position = point(1.5, 0.5),
                                  .instigator{7},
                                  .target{1},
                                  .type = collision_type::interior_against_exterior},
                        .segment = make_square_segment(exterior_id{1}, segment_from_id{edge_id{5}},
                                                       segment_to_id{edge_id{6}})});

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6, 7}});

    EXPECT_FALSE(expect_values(result).empty());
    ASSERT_EQ(state.graph.nodes.size(), 6U);
    expect_position(state, node_id{4}, point(0.5, 1.5));
    expect_position(state, node_id{5}, point(1.5, 0.5));
    expect_member_ends(state, member_numbers{{4, 5}}, node_id{4});
    expect_member_ends(state, member_numbers{{7}}, node_id{5});
}

// Three bisectors from one corner meet no pair, and close where they start.
void check_closure_ends_the_step()
{
    solver_state state = make_terminal_state(
        {.scene = {.hand_nodes = {},
                   .bisectors = {make_parallel_parented(node_id{0}, point(0, 1)),
                                 make_parallel_parented(node_id{0}, point(diagonal_unit, diagonal_unit)),
                                 make_parallel_parented(node_id{0}, point(1, 0))}},
         .turned = {}});

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6}});

    expect_children(result, {});
    EXPECT_EQ(state.graph.nodes.size(), 4U);
    expect_member_ends(state, member_numbers{{4, 5, 6}}, node_id{0});
    expect_retired(state, {4, 5, 6});
    for (skeleton_solver::interior_edge const& closed : state.graph.interior_edges)
    {
        EXPECT_TRUE(closed.culled) << "edge " << closed.edge_id.value;
    }
    expect_coaxial_completions(state, 0);
}

// The completion of 4 with 5 is the layer's one event: it merges on the ring and bears the bisector of the gap.
void check_completion_becomes_the_layer()
{
    solver_state state = make_completion_state();

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6}});

    expect_children(result, {{6, 7}});
    ASSERT_EQ(state.graph.nodes.size(), 8U);
    expect_position(state, node_id{7}, point(0.5, 1.0307764064044151));
    expect_member_ends(state, member_numbers{{4, 5}}, node_id{7});
    expect_member_ends(state, member_numbers{{6, 7}}, std::nullopt);
    expect_bisector(state, edge_id{7},
                    {.clockwise_parent = clockwise_parent_id{edge_id{0}},
                     .widdershins_parent = widdershins_parent_id{edge_id{2}},
                     .source = node_id{7}});
    expect_coaxial_completions(state, 1);
}

// The ladder completes 4 with the accepted 5 all the same, and a merge with one arrival left does nothing.
void check_merge_of_one_unaccepted_arrival_bears_nothing()
{
    solver_state state = make_completion_state();
    accept_hand_edge(state, edge_id{5});

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6}});

    expect_children(result, {{4, 6}});
    EXPECT_EQ(state.graph.nodes.size(), 7U);
    EXPECT_EQ(state.graph.edges.size(), 7U);
    expect_member_ends(state, member_numbers{{4, 6}}, std::nullopt);
    expect_coaxial_completions(state, 1);
}

// A memoised event at an infinite offset compares with nothing, its own self included, so the window is empty: the step
// has an event and climbs no ladder, resolves nothing and goes on whole.
void check_empty_window_beside_events_climbs_no_ladder()
{
    solver_state state = make_diverging_square_state();
    plant_merge(state, {.distance{positive_infinity}, .position = point(1, 1), .instigator{4}, .target{5}});
    solver_state const before = state;

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6}});

    expect_children(result, {{4, 5, 6}});
    expect_state_unchanged(state, before);
}

// Wall 1, a parent of the first birth of the two merges, is accepted: the events resolve and that birth is refused.
void check_accepted_parent_birth_is_returned()
{
    solver_state state = make_rectangle_state(4);
    accept_hand_edge(state, edge_id{1});

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6, 7}});

    expect_failure(result, step_failure_kind::accepted_parent);
    EXPECT_EQ(state.graph.nodes.size(), 6U);
    EXPECT_EQ(state.graph.edges.size(), 8U);
}

// A merge of 4 and 5, whose one gap between the antiparallel walls 1 and 3 runs (1, 0) and faces wall 2, beside a split
// by 4 of wall 2 reads no third front on one ring (SSC.D573), so the merge bears its gap's one bisector.
void check_third_front_is_not_read_on_one_ring()
{
    solver_state state = make_initialised_square_state();
    plant_merge(state, {.distance{0.5}, .position = point(0.5, 1.5), .instigator{4}, .target{5}});
    plant_split(state, {.event = {.distance{0.5},
                                  .position = point(1.5, 1),
                                  .instigator{4},
                                  .target{2},
                                  .type = collision_type::interior_against_exterior},
                        .segment = make_square_segment(exterior_id{2}, segment_from_id{edge_id{6}},
                                                       segment_to_id{edge_id{7}})});

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6, 7}});

    expect_children(result, {{6, 7, 8}});
    ASSERT_EQ(state.graph.edges.size(), 9U);
    expect_member_ends(state, member_numbers{{4, 5}}, node_id{4});
    expect_bisector(state, edge_id{8},
                    {.clockwise_parent = clockwise_parent_id{edge_id{1}},
                     .widdershins_parent = widdershins_parent_id{edge_id{3}},
                     .source = node_id{4}});
}

// The layer of never_whole_is_resolved_pairwise with a split by 5 of wall 2 on the segment (6, 7), farthest along 5,
// which the several-ring refusal would take as a split meeting a third front, as the first merge holding 5 holds
// neither end: on one ring it is never asked, so the merge of 5 and 6 resolves, the merge of 4 and 5 and the split find
// 5 accepted.
void check_split_meeting_a_third_front_on_one_ring_is_resolved()
{
    solver_state state = make_initialised_square_state();
    plant_merge(state, {.distance{0.5}, .position = point(0.75, 1.25), .instigator{4}, .target{5}});
    plant_merge(state, {.distance{0.5}, .position = point(0.5, 1.5), .instigator{5}, .target{6}});
    plant_split(state, {.event = {.distance{0.5},
                                  .position = point(1.25, 0.75),
                                  .instigator{5},
                                  .target{2},
                                  .type = collision_type::interior_against_exterior},
                        .segment = make_square_segment(exterior_id{2}, segment_from_id{edge_id{6}},
                                                       segment_to_id{edge_id{7}})});

    layer_result const result = handle_one_ring(state, member_numbers{{4, 5, 6, 7}});

    expect_children(result, {{4, 7, 8}});
    ASSERT_EQ(state.graph.nodes.size(), 5U);
    ASSERT_EQ(state.graph.edges.size(), 9U);
    expect_position(state, node_id{4}, point(0.5, 1.5));
    expect_member_ends(state, member_numbers{{5, 6}}, node_id{4});
    expect_member_ends(state, member_numbers{{4, 7, 8}}, std::nullopt);
}

// The empty window beside an event, on two rings: the layer resolves nothing, and its children find no final event
// (node 8 9), with nothing changed.
void check_several_rings_without_a_final_event_fail()
{
    solver_state state = make_diverging_square_state();
    plant_merge(state, {.distance{positive_infinity}, .position = point(1, 1), .instigator{4}, .target{5}});
    solver_state const before = state;

    layer_result const result =
        handle_rings(state, member_numbers{{4, 5, 6}}, {ring_numbers{{4, 5}}, ring_numbers{{6}}});

    expect_failure(result, step_failure_kind::no_final_event);
    expect_state_unchanged(state, before);
}

// The diamond hole's left corner, bisector 15, strikes wall 0 first, at the offset 2 / (1 + sqrt(2)) on y = 5: its two
// births join the rings into one, the outer ring's clockwise walk with the hole's diamond inside it at the split node.
void check_split_across_rings_joins_them()
{
    solver_state state = make_initialised_state(make_holed_quad_boundary(
        {point(0, 0), point(0, 10), point(10, 10), point(10, 0), point(3, 4), point(4, 5), point(3, 6), point(2, 5)}));

    layer_result const result = handle_driver_rings(state, member_numbers{{8, 9, 10, 11, 12, 13, 14, 15}});

    expect_children(result, {{8, 9, 10, 11, 12, 13, 14, 16, 17}});
    ASSERT_EQ(state.graph.nodes.size(), 9U);
    ASSERT_EQ(state.graph.edges.size(), 18U);
    expect_position(state, node_id{8}, point(0.8284271247461901, 5));
    expect_member_ends(state, member_numbers{{15}}, node_id{8});
    expect_member_ends(state, member_numbers{{8, 9, 10, 11, 12, 13, 14, 16, 17}}, std::nullopt);
    expect_bisector(state, edge_id{16},
                    {.clockwise_parent = clockwise_parent_id{edge_id{7}},
                     .widdershins_parent = widdershins_parent_id{edge_id{0}},
                     .source = node_id{8}});
    expect_bisector(state, edge_id{17},
                    {.clockwise_parent = clockwise_parent_id{edge_id{0}},
                     .widdershins_parent = widdershins_parent_id{edge_id{6}},
                     .source = node_id{8}});
}

// The notched rectangle of split_is_resolved_once_and_divides_the_ring with a hole in its left half, whose events all
// come at the offset 0.5 or later: the notch's split divides the outer ring as it does there, and the hole goes with
// the left ring, which the second partition birth claims.
void check_split_divides_a_ring_round_a_hole()
{
    solver_state state = make_initialised_state(
        make_boundary({point(0, 0), point(0, 4), point(3, 4), point(4, 1), point(5, 4), point(8, 4), point(8, 0),
                       point(1, 1.5), point(2, 1.5), point(2, 2.5), point(1, 2.5)},
                      {skeleton_solver::loop{.start = exterior_id{0}, .count = 7},
                       skeleton_solver::loop{.start = exterior_id{7}, .count = 4}}));

    layer_result const result =
        handle_driver_rings(state, member_numbers{{11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21}});

    expect_children(result, {{15, 16, 17, 22}, {11, 12, 13, 18, 19, 20, 21, 23}});
    ASSERT_EQ(state.graph.nodes.size(), 12U);
    ASSERT_EQ(state.graph.edges.size(), 24U);
    expect_position(state, node_id{11}, point(4, 0.24025307335204218));
    expect_member_ends(state, member_numbers{{14}}, node_id{11});
    expect_member_ends(state, member_numbers{{11, 12, 13, 15, 16, 17, 18, 19, 20, 21, 22, 23}}, std::nullopt);
    expect_bisector(state, edge_id{22},
                    {.clockwise_parent = clockwise_parent_id{edge_id{3}},
                     .widdershins_parent = widdershins_parent_id{edge_id{6}},
                     .source = node_id{11}});
    expect_bisector(state, edge_id{23},
                    {.clockwise_parent = clockwise_parent_id{edge_id{6}},
                     .widdershins_parent = widdershins_parent_id{edge_id{2}},
                     .source = node_id{11}});
}

std::vector<layer_failure_row> make_layer_failure_rows()
{
    // With no floor no point is near another, so no merge is anchored.
    solver_state unanchored = make_initialised_square_state();
    unanchored.tolerances.floor = skeleton_solver::perceptual_floor_length{0};

    solver_state endless_split = make_initialised_square_state();
    plant_split(endless_split, {.event = {.distance{0.5},
                                          .position = point(positive_infinity, 0),
                                          .instigator{4},
                                          .target{2},
                                          .type = collision_type::interior_against_exterior},
                                .segment = make_square_segment(exterior_id{2}, segment_from_id{edge_id{6}},
                                                               segment_to_id{edge_id{7}})});

    return {{.name = "no_layer_event_changes_nothing",
             .state = make_diverging_square_state(),
             .members = member_numbers{{4, 5, 6}},
             .failure = step_failure_kind::no_layer_event},
            {.name = "gathering_failure_is_returned",
             .state = make_broken_double_strike_state(),
             .members = member_numbers{{4, 6, 5}},
             .failure = step_failure_kind::broken_wavefront_link},
            {.name = "unanchored_merge_is_returned",
             .state = unanchored,
             .members = member_numbers{{4, 5, 6, 7}},
             .failure = step_failure_kind::unanchored_merge},
            {.name = "event_failure_is_returned",
             .state = endless_split,
             .members = member_numbers{{4, 5, 6, 7}},
             .failure = step_failure_kind::non_finite_node}};
}

void check_layer_failure(layer_failure_row const& row)
{
    solver_state state = row.state;

    layer_result const result = handle_one_ring(state, row.members);

    expect_failure(result, row.failure);
    expect_state_unchanged(state, row.state);
}

solver_state make_initialised_square_state()
{
    return make_initialised_state(make_square_boundary());
}

solver_state make_rectangle_state(double width)
{
    return make_initialised_state(make_boundary({point(width, 2), point(width, 0), point(0, 0), point(0, 2)},
                                                {{.start = exterior_id{0}, .count = 4}}));
}

// Three rays leaving one centre from beyond it: no pair meets and no rung applies.
solver_state make_diverging_square_state()
{
    wall_pair const parents{.clockwise = clockwise_parent_id{edge_id{0}},
                            .widdershins = widdershins_parent_id{edge_id{2}}};
    return make_terminal_state(make_diverging_setup({parents, parents, parents}, {}));
}

solver_state make_completion_state()
{
    solver_state state = make_terminal_state(make_completion_setup());
    link_ring(state, {4, 5, 6});
    return state;
}

layer_result handle_one_ring(solver_state& state, member_numbers const& members)
{
    return handle_rings(state, members, {ring_numbers{members.value}});
}

void expect_children(layer_result const& result, id_lists const& expected)
{
    EXPECT_EQ(list_children(expect_values(result)), expected);
}

void expect_position(solver_state const& state, node_id at, vector2 expected)
{
    expect_vector_near(skeleton_solver::detail::get_node(state.graph, at).position, expected, intersection_tolerance,
                       "node " + std::to_string(at.value));
}

void expect_member_ends(solver_state const& state, member_numbers const& members, std::optional<node_id> at)
{
    for (int const member : members.value)
    {
        EXPECT_EQ(target_of(state.graph, static_cast<std::size_t>(member)), at.has_value() ? at->value : -1)
            << "target of " << member;
        EXPECT_EQ(skeleton_solver::detail::is_accepted(state, edge_id{member}), at.has_value())
            << "acceptance of " << member;
    }
}

void expect_bisector(solver_state const& state, edge_id id, bisection expected)
{
    skeleton_solver::interior_edge const& born = skeleton_solver::detail::get_interior_edge(state.graph, id);
    EXPECT_EQ(born.clockwise_parent.value, expected.clockwise_parent.value) << "clockwise parent of " << id.value;
    EXPECT_EQ(born.widdershins_parent.value, expected.widdershins_parent.value) << "widdershins parent of " << id.value;
    EXPECT_EQ(skeleton_solver::detail::get_edge(state.graph, id).source, expected.source) << "source of " << id.value;
}
}
