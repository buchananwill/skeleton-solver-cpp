#include "coincident_events.h"
#include "collision_event.h"
#include "cross_ring_runs.h"
#include "edge_queries.h"
#include "layer_links.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "vertex_event.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <initializer_list>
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
using skeleton_solver::detail::coincident_merge;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::merge_arrivals;
using skeleton_solver::detail::merge_placement;
using skeleton_solver::detail::merge_termination;
using skeleton_solver::detail::ring_arrivals;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::wavefront_ring;
using skeleton_solver::detail::whole_merge;

using whole_numbers = std::vector<int>;
using whole_result = step_result<std::optional<std::vector<whole_merge>>>;

struct expected_whole
{
    whole_numbers edges;
    whole_numbers ring;
};

using expected_wholes = std::vector<expected_whole>;

struct whole_row
{
    std::string name;
    std::vector<whole_numbers> rings;
    std::vector<hand_event> given;
    std::optional<expected_wholes> expected; // absent where the events are not whole
};

void add_find_whole_rows();
void add_bear_whole_rows();
void check_find_whole(whole_row const& row);
void check_find_whole_passes_unanchored_through();
void check_bear_whole_ring_placement_bears_what_bear_merge_bears();
void check_bear_whole_bears_the_terminations_arrivals_and_node();
[[nodiscard]] std::vector<wavefront_ring> make_rings(std::vector<whole_numbers> const& numbers);
[[nodiscard]] whole_merge make_ring_merge(whole_numbers const& edges, whole_numbers const& ring);
[[nodiscard]] merge_termination make_termination(whole_numbers const& arrivals, node_id node);
[[nodiscard]] std::vector<int> number_links(solver_state const& state, edge_id id);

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
         .rings = {{4, 5, 6, 7}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(5, 0), .instigator{6}, .target{7}}},
         .expected = expected_wholes{{.edges = {4, 5}, .ring = {4, 5, 6, 7}}, {.edges = {6, 7}, .ring = {4, 5, 6, 7}}}},
        {.name = "merges_in_canonical_order",
         .rings = {{4, 5, 6, 7}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{6}, .target{7}},
                   {.distance{2}, .position = point(5, 0), .instigator{4}, .target{5}}},
         .expected = expected_wholes{{.edges = {4, 5}, .ring = {4, 5, 6, 7}}, {.edges = {6, 7}, .ring = {4, 5, 6, 7}}}},
        {.name = "a_merge_is_placed_on_the_first_ring_that_holds_it",
         .rings = {{8, 9}, {4, 5, 6, 7}, {4, 5}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}}},
         .expected = expected_wholes{{.edges = {4, 5}, .ring = {4, 5, 6, 7}}}},
        {.name = "a_merge_on_no_one_ring_is_not_whole",
         .rings = {{4, 5}, {6, 7}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(0, 0), .instigator{5}, .target{6}}},
         .expected = std::nullopt},
        {.name = "one_merge_on_no_ring_leaves_the_set_not_whole",
         .rings = {{4, 5, 6, 7}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(5, 0), .instigator{6}, .target{9}}},
         .expected = std::nullopt},
        {.name = "merges_sharing_an_edge_are_not_whole",
         .rings = {{4, 5, 6, 7}},
         .given = {{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(5, 0), .instigator{5}, .target{6}}},
         .expected = std::nullopt},
        {.name = "only_interior_pairs_and_non_adjacent_pairs_are_merged",
         .rings = {{4, 5, 6, 7, 8}},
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
         .expected = expected_wholes{{.edges = {4, 5, 6, 8}, .ring = {4, 5, 6, 7, 8}}}},
        {.name = "no_event_is_whole_with_no_merge",
         .rings = {{4, 5, 6, 7}},
         .given = {},
         .expected = expected_wholes{}},
        {.name = "a_split_alone_is_whole_with_no_merge",
         .rings = {{4, 5, 6, 7}},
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
    add_test("skeleton.solve_stages.merges.whole.bear.ring_placement_bears_what_bear_merge_bears",
             check_bear_whole_ring_placement_bears_what_bear_merge_bears);
    add_test("skeleton.solve_stages.merges.whole.bear.bears_the_terminations_arrivals_and_node",
             check_bear_whole_bears_the_terminations_arrivals_and_node);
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
        EXPECT_EQ(list_ids(placed.merge.edges), expected[index].edges) << name << " edges";
        ASSERT_TRUE(std::holds_alternative<wavefront_ring>(placed.placement)) << name << " is not on a ring";
        EXPECT_EQ(list_ids(std::get<wavefront_ring>(placed.placement).value), expected[index].ring) << name << " ring";
        EXPECT_FALSE(placed.meeting.has_value()) << name << " meeting";
    }
}

void check_find_whole_passes_unanchored_through()
{
    solver_state state = make_linked_square_state();
    state.tolerances.floor = perceptual_floor_length{0};
    std::vector<hand_event> const given{hand_event{.distance{1}, .position = point(0, 0), .instigator{4}, .target{5}}};
    std::vector<collision_event> const events = make_hand_events(given);
    std::vector<wavefront_ring> const rings = make_rings(std::vector<whole_numbers>{{4, 5, 6, 7}});
    expect_failure(skeleton_solver::detail::find_whole_events(state, rings, events),
                   step_failure_kind::unanchored_merge);
}

// A ring placement bears the collapse of 4 and 5: the same births and links as `bear_merge` for those arrivals.
void check_bear_whole_ring_placement_bears_what_bear_merge_bears()
{
    solver_state whole_state = make_linked_square_state();
    layer_links whole_layer;
    std::vector<birth_token> const whole_born = skeleton_solver::detail::bear_whole_merge(
        whole_state, whole_layer, make_ring_merge({4, 5}, {4, 5, 6, 7}), make_termination({4, 5}, node_id{1}));
    solver_state merge_state = make_linked_square_state();
    layer_links merge_layer;
    std::vector<birth_token> const merge_born =
        skeleton_solver::detail::bear_merge(merge_state, merge_layer,
                                            ring_arrivals{.ring = wavefront_ring{make_edge_ids({4, 5, 6, 7})},
                                                          .arrivals = merge_arrivals{make_edge_ids({4, 5})}},
                                            node_id{1});
    ASSERT_EQ(whole_born.size(), 1U);
    ASSERT_EQ(merge_born.size(), 1U);
    EXPECT_EQ(whole_born.front().value, merge_born.front().value);
    expect_birth_parents(whole_layer, birth_token{0}, clockwise_parent_number{1}, widdershins_parent_number{3});
    expect_birth_links(whole_layer, birth_token{0}, clockwise_number{6}, widdershins_number{7});
    for (int const id : {4, 5, 6, 7})
    {
        EXPECT_EQ(number_links(whole_state, edge_id{id}), number_links(merge_state, edge_id{id})) << "links of " << id;
    }
    expect_links(whole_state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(whole_state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
}

// The merge's own edges, 4 to 6, are not the arrivals: 6 was accepted already, so only the termination's 4 and 5
// retire.
void check_bear_whole_bears_the_terminations_arrivals_and_node()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born = skeleton_solver::detail::bear_whole_merge(
        state, layer, make_ring_merge({4, 5, 6}, {4, 5, 6, 7}), make_termination({4, 5}, node_id{3}));
    ASSERT_EQ(born.size(), 1U);
    EXPECT_EQ(layer.births.front().born.source.value, 3);
    expect_birth_links(layer, birth_token{0}, clockwise_number{6}, widdershins_number{7});
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(0)});
}

std::vector<wavefront_ring> make_rings(std::vector<whole_numbers> const& numbers)
{
    std::vector<wavefront_ring> rings;
    for (whole_numbers const& ring : numbers)
    {
        rings.push_back(wavefront_ring{make_edge_ids(ring)});
    }
    return rings;
}

whole_merge make_ring_merge(whole_numbers const& edges, whole_numbers const& ring)
{
    return whole_merge{.merge = coincident_merge{.position = skeleton_solver::detail::merge_position{point(0, 0)},
                                                 .edges = make_edge_ids(edges),
                                                 .anchor = skeleton_solver::detail::merge_anchor{point(0, 0)}},
                       .placement = merge_placement{wavefront_ring{make_edge_ids(ring)}},
                       .meeting = std::nullopt};
}

merge_termination make_termination(whole_numbers const& arrivals, node_id node)
{
    return merge_termination{.arrivals = merge_arrivals{make_edge_ids(arrivals)}, .node = node};
}

std::vector<int> number_links(solver_state const& state, edge_id id)
{
    skeleton_solver::detail::wavefront_links const& links = state.wavefront[skeleton_solver::detail::to_slot(id)];
    return {number_link(links.clockwise.value), number_link(links.widdershins.value)};
}
}
