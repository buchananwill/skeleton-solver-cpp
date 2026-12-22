#include "collision_event.h"
#include "cross_ring_runs.h"
#include "layer_links.h"
#include "merge_types.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "vertex_event.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::cross_ring_runs;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::merge_arrivals;
using skeleton_solver::detail::merge_placement;
using skeleton_solver::detail::merge_run;
using skeleton_solver::detail::merge_termination;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::wavefront_ring;
using skeleton_solver::detail::whole_merge;

using whole_result = step_result<std::optional<std::vector<whole_merge>>>;
using bear_result = step_result<std::vector<birth_token>>;

struct expected_whole
{
    merge_edge_numbers edges;
    ring_numbers ring;
};

using expected_wholes = std::vector<expected_whole>;

// A merge whose edges are its arrivals, on one ring, and the node it terminates at.
struct ring_bearing
{
    ring_numbers ring;
    arrival_numbers arrivals;
    node_id node;
};

struct whole_row
{
    std::string name;
    std::vector<ring_numbers> rings;
    std::vector<hand_event> given;
    std::optional<expected_wholes> expected; // absent where the events are not whole
};

void add_find_whole_rows();
void add_bear_whole_rows();
void check_find_whole(whole_row const& row);
void check_find_whole_passes_unanchored_through();
void check_bear_whole_ring_placement_bears_what_bear_merge_bears_and_retires();
void check_bear_whole_bears_the_terminations_arrivals_and_node();
void check_bear_whole_collapse_links_before_it_retires();
void check_bear_whole_two_runs_link_every_gap_before_any_retires();
void check_bear_whole_ring_of_two_links_as_read_before_the_retire();
void check_bear_whole_whole_ring_bears_nothing_and_retires();
void check_bear_whole_cross_ring_placement_is_refused_and_changes_nothing();
[[nodiscard]] whole_merge make_ring_merge(merge_edge_numbers const& edges, ring_numbers const& ring);
[[nodiscard]] merge_termination make_termination(arrival_numbers const& arrivals, node_id node);
[[nodiscard]] std::vector<birth_token> bear_on_ring(solver_state& state, layer_links& layer,
                                                    ring_bearing const& bearing);
[[nodiscard]] std::vector<birth_token> expect_born(bear_result const& result);

void add_whole_event_rows()
{
    add_find_whole_rows();
    add_bear_whole_rows();
}

// Events 64, on a step of one ring: whole means every merge on one ring and no edge in two merges.
void add_find_whole_rows()
{
    std::vector<whole_row> const rows{
        {.name = "every_merge_on_one_ring",
         .rings = {ring_numbers{{4, 5, 6, 7}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(5, 0), .instigator{6}, .target{7}}},
         .expected = expected_wholes{{.edges = merge_edge_numbers{{4, 5}}, .ring = ring_numbers{{4, 5, 6, 7}}},
                                     {.edges = merge_edge_numbers{{6, 7}}, .ring = ring_numbers{{4, 5, 6, 7}}}}},
        {.name = "merges_in_canonical_order",
         .rings = {ring_numbers{{4, 5, 6, 7}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{6}, .target{7}},
                   {.distance{2}, .position = point(5, 0), .instigator{4}, .target{5}}},
         .expected = expected_wholes{{.edges = merge_edge_numbers{{4, 5}}, .ring = ring_numbers{{4, 5, 6, 7}}},
                                     {.edges = merge_edge_numbers{{6, 7}}, .ring = ring_numbers{{4, 5, 6, 7}}}}},
        {.name = "a_merge_is_placed_on_the_first_ring_that_holds_it",
         .rings = {ring_numbers{{8, 9}}, ring_numbers{{4, 5, 6, 7}}, ring_numbers{{4, 5}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}}},
         .expected = expected_wholes{{.edges = merge_edge_numbers{{4, 5}}, .ring = ring_numbers{{4, 5, 6, 7}}}}},
        {.name = "a_merge_on_no_one_ring_is_not_whole",
         .rings = {ring_numbers{{4, 5}}, ring_numbers{{6, 7}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(0, 0), .instigator{5}, .target{6}}},
         .expected = std::nullopt},
        {.name = "one_merge_on_no_ring_leaves_the_set_not_whole",
         .rings = {ring_numbers{{4, 5, 6, 7}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(5, 0), .instigator{6}, .target{9}}},
         .expected = std::nullopt},
        {.name = "merges_sharing_an_edge_are_not_whole",
         .rings = {ring_numbers{{4, 5, 6, 7}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(5, 0), .instigator{5}, .target{6}}},
         .expected = std::nullopt},
        {.name = "only_interior_pairs_and_non_adjacent_pairs_are_merged",
         .rings = {ring_numbers{{4, 5, 6, 7, 8}}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1},
                    .position = point(0, 0),
                    .instigator{6},
                    .target{8},
                    .type = collision_type::interior_non_adjacent},
                   {.distance{1},
                    .position = point(0, 0),
                    .instigator{7},
                    .target{0},
                    .type = collision_type::interior_against_exterior},
                   {.distance{1},
                    .position = point(0, 0),
                    .instigator{7},
                    .target{5},
                    .type = collision_type::phantom_divergent_offset},
                   {.distance{1},
                    .position = point(0, 0),
                    .instigator{7},
                    .target{6},
                    .type = collision_type::out_of_bounds}},
         .expected =
             expected_wholes{{.edges = merge_edge_numbers{{4, 5, 6, 8}}, .ring = ring_numbers{{4, 5, 6, 7, 8}}}}},
        {.name = "no_event_is_whole_with_no_merge",
         .rings = {ring_numbers{{4, 5, 6, 7}}},
         .given = {},
         .expected = expected_wholes{}},
        {.name = "a_split_alone_is_whole_with_no_merge",
         .rings = {ring_numbers{{4, 5, 6, 7}}},
         .given = {{.distance{1},
                    .position = point(0, 0),
                    .instigator{4},
                    .target{0},
                    .type = collision_type::interior_against_exterior}},
         .expected = expected_wholes{}}};
    for (whole_row const& row : rows)
    {
        add_test("skeleton.solve_stages.merges.whole.find." + row.name, [row] { check_find_whole(row); });
    }
    add_test("skeleton.solve_stages.merges.whole.find.unanchored_merge_passes_through",
             check_find_whole_passes_unanchored_through);
}

void add_bear_whole_rows()
{
    add_test("skeleton.solve_stages.merges.whole.bear.ring_placement_bears_what_bear_merge_bears_and_retires",
             check_bear_whole_ring_placement_bears_what_bear_merge_bears_and_retires);
    add_test("skeleton.solve_stages.merges.whole.bear.bears_the_terminations_arrivals_and_node",
             check_bear_whole_bears_the_terminations_arrivals_and_node);
    add_test("skeleton.solve_stages.merges.whole.bear.collapse_links_before_it_retires",
             check_bear_whole_collapse_links_before_it_retires);
    add_test("skeleton.solve_stages.merges.whole.bear.two_runs_link_every_gap_before_any_retires",
             check_bear_whole_two_runs_link_every_gap_before_any_retires);
    add_test("skeleton.solve_stages.merges.whole.bear.ring_of_two_links_as_read_before_the_retire",
             check_bear_whole_ring_of_two_links_as_read_before_the_retire);
    add_test("skeleton.solve_stages.merges.whole.bear.whole_ring_bears_nothing_and_retires",
             check_bear_whole_whole_ring_bears_nothing_and_retires);
    add_test("skeleton.solve_stages.merges.whole.bear.cross_ring_placement_is_refused_and_changes_nothing",
             check_bear_whole_cross_ring_placement_is_refused_and_changes_nothing);
}

void check_find_whole(whole_row const& row)
{
    solver_state const state = make_linked_square_state();
    std::vector<collision_event> const events = make_hand_events(row.given);
    std::vector<wavefront_ring> const rings = make_rings(row.rings);
    whole_result const result = skeleton_solver::detail::find_whole_events(state, rings, events);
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
    expected_wholes const& expected = row.expected.value();
    ASSERT_EQ(whole->size(), expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index)
    {
        std::string const name = "merge " + std::to_string(index);
        whole_merge const& placed = whole->at(index);
        EXPECT_EQ(list_ids(placed.merge.edges), expected[index].edges.value) << name << " edges";
        ASSERT_TRUE(std::holds_alternative<wavefront_ring>(placed.placement)) << name << " is not on a ring";
        EXPECT_EQ(list_ids(std::get<wavefront_ring>(placed.placement).value), expected[index].ring.value)
            << name << " ring";
        EXPECT_FALSE(placed.meeting.has_value()) << name << " meeting";
    }
}

void check_find_whole_passes_unanchored_through()
{
    solver_state state = make_linked_square_state();
    state.tolerances.floor = perceptual_floor_length{0};
    std::vector<hand_event> const given{hand_event{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}}};
    std::vector<collision_event> const events = make_hand_events(given);
    std::vector<wavefront_ring> const rings = make_rings({ring_numbers{{4, 5, 6, 7}}});
    expect_failure(skeleton_solver::detail::find_whole_events(state, rings, events),
                   step_failure_kind::unanchored_merge);
}

// A ring placement bears the collapse of 4 and 5 as `bear_merge` does, the same births and links, and then retires the
// arrivals, which `bear_merge` leaves live.
void check_bear_whole_ring_placement_bears_what_bear_merge_bears_and_retires()
{
    solver_state whole_state = make_linked_square_state();
    layer_links whole_layer;
    std::vector<birth_token> const whole_born =
        bear_on_ring(whole_state, whole_layer,
                     {.ring = ring_numbers{{4, 5, 6, 7}}, .arrivals = arrival_numbers{{4, 5}}, .node = node_id{1}});
    solver_state merge_state = make_linked_square_state();
    layer_links merge_layer;
    std::vector<birth_token> const merge_born = skeleton_solver::detail::bear_merge(
        merge_state, merge_layer, make_ring_arrivals(ring_numbers{{4, 5, 6, 7}}, arrival_numbers{{4, 5}}), node_id{1});
    ASSERT_EQ(whole_born.size(), 1U);
    ASSERT_EQ(merge_born.size(), 1U);
    EXPECT_EQ(whole_born.front().value, merge_born.front().value);
    for (int const id : {6, 7})
    {
        EXPECT_EQ(number_links(whole_state, edge_id{id}), number_links(merge_state, edge_id{id})) << "links of " << id;
    }
    expect_retired(whole_state, {4, 5});
    expect_live(merge_state, {4, 5});
}

// The merge's own edges, 4 to 6, are not the arrivals: 6 was accepted already, so only the termination's 4 and 5
// retire.
void check_bear_whole_bears_the_terminations_arrivals_and_node()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    bear_result const result = skeleton_solver::detail::bear_whole_merge(
        state, layer, make_ring_merge(merge_edge_numbers{{4, 5, 6}}, ring_numbers{{4, 5, 6, 7}}),
        make_termination(arrival_numbers{{4, 5}}, node_id{3}));
    ASSERT_EQ(expect_born(result).size(), 1U);
    EXPECT_EQ(layer.births.front().born.source.value, 3);
    expect_birth_links(layer, birth_token{0}, clockwise_number{6}, widdershins_number{7});
    expect_retired(state, {4, 5});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(0)});
}

// 59: the gap reads the arrivals' neighbours before they retire, so it is the collapse of 4 and 5 that links 6 and 7.
void check_bear_whole_collapse_links_before_it_retires()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born = bear_on_ring(
        state, layer, {.ring = ring_numbers{{4, 5, 6, 7}}, .arrivals = arrival_numbers{{5, 4}}, .node = node_id{1}});
    ASSERT_EQ(born.size(), 1U);
    expect_birth_parents(layer, birth_token{0}, clockwise_parent_number{1}, widdershins_parent_number{3});
    expect_birth_links(layer, birth_token{0}, clockwise_number{6}, widdershins_number{7});
    expect_retired(state, {4, 5});
    expect_links(state, edge_id{7}, clockwise_number{to_token_number(0)}, widdershins_number{6});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(0)});
}

// 59: two runs on a ring of four; both gaps are linked from the ring as it stood, then 4 and 6 retire.
void check_bear_whole_two_runs_link_every_gap_before_any_retires()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born = bear_on_ring(
        state, layer, {.ring = ring_numbers{{4, 5, 6, 7}}, .arrivals = arrival_numbers{{6, 4}}, .node = node_id{2}});
    ASSERT_EQ(born.size(), 2U);
    expect_birth_parents(layer, birth_token{0}, clockwise_parent_number{0}, widdershins_parent_number{1});
    expect_birth_parents(layer, birth_token{1}, clockwise_parent_number{2}, widdershins_parent_number{3});
    expect_birth_links(layer, birth_token{0}, clockwise_number{5}, widdershins_number{5});
    expect_birth_links(layer, birth_token{1}, clockwise_number{7}, widdershins_number{7});
    expect_retired(state, {4, 6});
    expect_links(state, edge_id{5}, clockwise_number{to_token_number(0)}, widdershins_number{to_token_number(0)});
    expect_links(state, edge_id{7}, clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(1)});
}

// 59: on a ring of two the gap's bisector stands between the other bisector and itself, as read before 4 retires.
void check_bear_whole_ring_of_two_links_as_read_before_the_retire()
{
    solver_state state = make_linked_square_state();
    link_ring(state, {4, 5});
    layer_links layer;
    std::vector<birth_token> const born = bear_on_ring(
        state, layer, {.ring = ring_numbers{{4, 5}}, .arrivals = arrival_numbers{{4}}, .node = node_id{0}});
    ASSERT_EQ(born.size(), 1U);
    expect_birth_parents(layer, birth_token{0}, clockwise_parent_number{0}, widdershins_parent_number{3});
    expect_birth_links(layer, birth_token{0}, clockwise_number{5}, widdershins_number{5});
    expect_retired(state, {4});
    expect_links(state, edge_id{5}, clockwise_number{to_token_number(0)}, widdershins_number{to_token_number(0)});
}

// Arrivals that are the whole ring bear nothing, and still retire once.
void check_bear_whole_whole_ring_bears_nothing_and_retires()
{
    solver_state state = make_linked_square_state();
    link_ring(state, {4, 5});
    layer_links layer;
    std::vector<birth_token> const born = bear_on_ring(
        state, layer, {.ring = ring_numbers{{4, 5}}, .arrivals = arrival_numbers{{5, 4}}, .node = node_id{0}});
    EXPECT_TRUE(born.empty());
    expect_layer_empty(layer);
    expect_retired(state, {4, 5});
}

// The cross-ring placement is node 8's to bear: here it is refused, with the wavefront and the layer as they were.
void check_bear_whole_cross_ring_placement_is_refused_and_changes_nothing()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    whole_merge const cross{
        .merge = make_origin_merge({4, 5}),
        .placement = merge_placement{cross_ring_runs{merge_run{make_edge_ids({4})}, merge_run{make_edge_ids({6})}}},
        .meeting = std::nullopt};
    expect_failure(skeleton_solver::detail::bear_whole_merge(state, layer, cross,
                                                             make_termination(arrival_numbers{{4, 6}}, node_id{0})),
                   step_failure_kind::several_rings);
    expect_layer_empty(layer);
    expect_live(state, {4, 5, 6, 7});
    EXPECT_EQ(number_links(state, edge_id{4}), (std::vector<int>{5, 7}));
}

std::vector<birth_token> bear_on_ring(solver_state& state, layer_links& layer, ring_bearing const& bearing)
{
    return expect_born(skeleton_solver::detail::bear_whole_merge(
        state, layer, make_ring_merge(merge_edge_numbers{bearing.arrivals.value}, bearing.ring),
        make_termination(bearing.arrivals, bearing.node)));
}

std::vector<birth_token> expect_born(bear_result const& result)
{
    if (!std::holds_alternative<std::vector<birth_token>>(result))
    {
        fail_wrong_alternative("a failure where births were expected");
        return {};
    }
    return std::get<std::vector<birth_token>>(result);
}

whole_merge make_ring_merge(merge_edge_numbers const& edges, ring_numbers const& ring)
{
    return whole_merge{.merge = make_origin_merge(edges.value),
                       .placement = merge_placement{make_ring(ring)},
                       .meeting = std::nullopt};
}

merge_termination make_termination(arrival_numbers const& arrivals, node_id node)
{
    return merge_termination{.arrivals = merge_arrivals{make_edge_ids(arrivals.value)}, .node = node};
}
}
