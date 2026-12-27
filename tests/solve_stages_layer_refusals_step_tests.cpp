#include "collision_event.h"
#include "default_floor.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_driver_states.h"
#include "solve_stages_flat_ring_states.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Node 8 7's rows of the layer, through handle_layer: each refusal with exactly what changed before it. Gathering reads
// the memo for a convex instigator, so the rows plant the events they need there.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_output;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::wavefront_ring;

using layer_result = step_result<std::vector<step_input>>;

inline constexpr std::string_view layer_refusal_step_prefix = "skeleton.solve_stages.layer_refusals.step.";

// Events planted at the offset 0.5 on the holed boundary, whose own events all come at 1: the outer ring is 8 to 11 and
// the hole's 12 to 15.
struct unsettled_row
{
    std::string name;
    std::vector<hand_event> merges;
    std::vector<hand_split> splits;
    step_failure_kind expected{};
};

void add_unsettled_rows();
void check_unsettled_layer(unsettled_row const& row);
void check_no_event_across_rings_climbs_no_ladder();
void check_flat_ring_refused_after_the_layer_is_borne();
void check_components_refused_after_flat_rings_close();
void check_a_refused_steps_source_holds_its_own_births();
// The ridge ring 4 to 7, the collapsing ring 8 to 10 and ring 11 to 14, which crosses itself with lobes of unequal
// area, each linked, with every pair of them memoised.
[[nodiscard]] solver_state make_crossing_beside_ridge_state();
[[nodiscard]] hand_event make_planted_pair(int instigator, int target, vector2 position);
[[nodiscard]] hand_split make_planted_split(int instigator, exterior_id wall, segment_from_id from, segment_to_id to);
// Three members standing at their sources along wall 0, linked as one ring, and memoised to merge whole at one point at
// the offset 1: the layer's one event, which closes the ring at a node of its own and bears nothing.
[[nodiscard]] wavefront_ring add_collapsing_ring(solver_state& state);
// Every pair of `members` that holds no planted event is memoised with none.
void memoise_quiet_pairs(solver_state& state, std::vector<int> const& members);
void expect_collapsed(solver_state const& state, std::vector<int> const& ids, std::size_t node_count);

void add_layer_refusal_step_rows()
{
    std::string const prefix{layer_refusal_step_prefix};
    add_test(prefix + "no_event_across_rings_climbs_no_ladder", check_no_event_across_rings_climbs_no_ladder);
    add_unsettled_rows();
    add_test(prefix + "flat_ring_refused_after_the_layer_is_borne", check_flat_ring_refused_after_the_layer_is_borne);
    add_test(prefix + "components_refused_after_flat_rings_close", check_components_refused_after_flat_rings_close);
    add_test(prefix + "refused_steps_source_holds_its_own_births", check_a_refused_steps_source_holds_its_own_births);
}

void add_unsettled_rows()
{
    std::vector<unsettled_row> const rows{
        // The merge of 8 and 9 is whole on the outer ring, and its splits strike walls 4 and 5 of the hole.
        {.name = "third_front_without_a_cut_refuses_the_whole_layer",
         .merges = {make_planted_pair(8, 9, point(0.5, 3))},
         .splits = {make_planted_split(8, exterior_id{4}, segment_from_id{edge_id{12}}, segment_to_id{edge_id{13}}),
                    make_planted_split(9, exterior_id{5}, segment_from_id{edge_id{13}}, segment_to_id{edge_id{14}})},
         .expected = step_failure_kind::third_front_refused},
        // Two runs of the outer ring and one of the hole: no placement, so the layer goes pairwise.
        {.name = "merge_of_two_runs_and_a_hole_is_unpaired",
         .merges = {make_planted_pair(8, 10, point(1, 1)), make_planted_pair(10, 12, point(1, 1))},
         .splits = {},
         .expected = step_failure_kind::merge_across_rings_unpaired},
        {.name = "shared_merges_beside_an_event_across_rings_refuse",
         .merges = {make_planted_pair(8, 9, point(0.5, 3)), make_planted_pair(9, 10, point(3, 5.5)),
                    make_planted_pair(11, 12, point(1, 1))},
         .splits = {},
         .expected = step_failure_kind::merges_share_across_rings},
        // The merges share 9 on the outer ring, and 8 strikes the hole's wall 7, whose ends arrive at neither.
        {.name = "split_meeting_a_third_front_refuses_the_pairwise_layer",
         .merges = {make_planted_pair(8, 9, point(0.5, 3)), make_planted_pair(9, 10, point(3, 5.5))},
         .splits = {make_planted_split(8, exterior_id{7}, segment_from_id{edge_id{15}}, segment_to_id{edge_id{12}})},
         .expected = step_failure_kind::split_meets_third_front},
    };
    for (unsettled_row const& row : rows)
    {
        add_test(std::string{layer_refusal_step_prefix} + row.name, [row] { check_unsettled_layer(row); });
    }
}

// The memo alone changes: the refusal comes before the first event is resolved.
void check_unsettled_layer(unsettled_row const& row)
{
    solver_state state = make_initialised_state(make_holed_boundary());
    for (hand_event const& merge : row.merges)
    {
        plant_merge(state, merge);
    }
    for (hand_split const& split : row.splits)
    {
        plant_split(state, split);
    }
    solver_state const before = state;

    layer_result const result = handle_driver_rings(state, member_numbers{{8, 9, 10, 11, 12, 13, 14, 15}});

    expect_failure(result, row.expected);
    expect_state_unchanged(state, before);
}

// Three bisectors from one corner meet no pair: on one ring the ladder closes them where they start
// (layer.closure_ends_the_step); read as two rings, the step is refused before the first rung, the memo alone changed.
void check_no_event_across_rings_climbs_no_ladder()
{
    solver_state state = make_terminal_state(
        {.scene = {.hand_nodes = {},
                   .bisectors = {make_parallel_parented(node_id{0}, point(0, 1)),
                                 make_parallel_parented(node_id{0}, point(diagonal_unit, diagonal_unit)),
                                 make_parallel_parented(node_id{0}, point(1, 0))}},
         .turned = {}});
    solver_state const before = state;

    layer_result const result =
        handle_rings(state, member_numbers{{4, 5, 6}}, {ring_numbers{{4, 5}}, ring_numbers{{6}}});

    expect_failure(result, step_failure_kind::no_event_across_rings);
    expect_state_unchanged(state, before);
}

// The base flat ring, 5 to 7, is older: its level members a and b were not born in this layer. The layer resolves and
// is borne, closing ring 8 to 10 at its node, and then the flat ring is refused unclosed.
void check_flat_ring_refused_after_the_layer_is_borne()
{
    solver_state state = make_base_state(default_floor);
    add_base_ring(state);
    wavefront_ring const collapsing = add_collapsing_ring(state);
    member_numbers const members{{5, 6, 7, 8, 9, 10}};
    memoise_quiet_pairs(state, members.value);
    std::size_t const node_count = state.graph.nodes.size();

    layer_result const result =
        handle_rings(state, members, {ring_numbers{{5, 6, 7}}, ring_numbers{list_ids(collapsing.value)}});

    expect_failure(result, step_failure_kind::flat_level_not_newborn);
    expect_collapsed(state, {8, 9, 10}, node_count);
    expect_live(state, {5, 6, 7});
    EXPECT_EQ(state.graph.edges.size(), 11U) << "no ridge is born";
    EXPECT_TRUE(state.diagnostics.empty());
}

// The ridge ring, 4 to 7, closes though older, bearing its ridge 15; then ring 11 to 14, which crosses itself with
// lobes of unequal area, is refused by the components and stays as it was.
void check_components_refused_after_flat_rings_close()
{
    solver_state state = make_crossing_beside_ridge_state();
    std::size_t const node_count = state.graph.nodes.size();

    layer_result const result =
        handle_rings(state, member_numbers{{4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14}},
                     {ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10}}, ring_numbers{{11, 12, 13, 14}}});

    expect_failure(result, step_failure_kind::ring_crosses_itself);
    expect_collapsed(state, {8, 9, 10}, node_count);
    ASSERT_EQ(state.graph.edges.size(), 16U) << "the ridge is born";
    expect_accepted(state, {4, 5, 6, 7, 15});
    expect_retired(state, {4, 5, 6, 7});
    expect_live(state, {11, 12, 13, 14});
    EXPECT_TRUE(state.diagnostics.empty());
}

// Through the driver (SSC.D667): taken whole, the refused step's failure names its members and the ridge 15 it bore.
// With a second collapsing ring, 15 to 17, and taken as two inputs, the ridge 18 is the first input's birth, and the
// second input, refused, names its members alone.
void check_a_refused_steps_source_holds_its_own_births()
{
    solver_state whole = make_crossing_beside_ridge_state();
    std::vector<step_input> const one_input{make_step_input({4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14})};
    step_output const together = skeleton_solver::detail::advance_steps(whole, one_input);
    EXPECT_EQ(together.failures, (std::vector<step_failure_kind>{step_failure_kind::ring_crosses_itself}));
    EXPECT_EQ(list_failure_sources(together.failure_sources),
              (std::vector<std::vector<int>>{{4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}}));

    solver_state apart = make_crossing_beside_ridge_state();
    static_cast<void>(add_collapsing_ring(apart));
    memoise_quiet_pairs(apart, {11, 12, 13, 14, 15, 16, 17});
    std::vector<step_input> const two_inputs{make_step_input({4, 5, 6, 7, 8, 9, 10}),
                                             make_step_input({11, 12, 13, 14, 15, 16, 17})};
    step_output const separately = skeleton_solver::detail::advance_steps(apart, two_inputs);
    ASSERT_EQ(apart.graph.edges.size(), 19U) << "the first input bears the ridge";
    EXPECT_EQ(separately.failures, (std::vector<step_failure_kind>{step_failure_kind::ring_crosses_itself}));
    EXPECT_EQ(list_failure_sources(separately.failure_sources),
              (std::vector<std::vector<int>>{{11, 12, 13, 14, 15, 16, 17}}));
}

solver_state make_crossing_beside_ridge_state()
{
    flat_scene scene = make_ridge_scene();
    solver_state state = std::move(scene.state);
    link_ring(state, list_ids(scene.ring.value));
    static_cast<void>(add_collapsing_ring(state));
    add_linked_corners(state, {point(20, 20), point(24, 24), point(24, 20), point(20, 22)});
    memoise_quiet_pairs(state, {4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14});
    return state;
}

hand_event make_planted_pair(int instigator, int target, vector2 position)
{
    return hand_event{.distance{0.5}, .position = position, .instigator{instigator}, .target{target}};
}

hand_split make_planted_split(int instigator, exterior_id wall, segment_from_id from, segment_to_id to)
{
    return hand_split{.event = {.distance{0.5},
                                .position = point(1, 1),
                                .instigator{instigator},
                                .target{wall.value},
                                .type = collision_type::interior_against_exterior},
                      .segment = make_square_segment(wall, from, to)};
}

wavefront_ring add_collapsing_ring(solver_state& state)
{
    std::size_t const first = state.graph.edges.size();
    add_linked_corners(state, {point(50, 50), point(50, 51), point(51, 50)});
    auto const id = [first](std::size_t offset) { return static_cast<int>(first + offset); };
    vector2 const closing = point(50.25, 50.25);
    plant_merge(state, {.distance{1}, .position = closing, .instigator{id(0)}, .target{id(1)}});
    plant_merge(state, {.distance{1}, .position = closing, .instigator{id(1)}, .target{id(2)}});
    return wavefront_ring{{edge_id{id(0)}, edge_id{id(1)}, edge_id{id(2)}}};
}

void memoise_quiet_pairs(solver_state& state, std::vector<int> const& members)
{
    for (int const instigator : members)
    {
        for (int const target : members)
        {
            state.memo.events.try_emplace(std::array<int, 2>{instigator, target});
        }
    }
}

// Each of `ids` ends at the one node the layer added, accepted and retired.
void expect_collapsed(solver_state const& state, std::vector<int> const& ids, std::size_t node_count)
{
    ASSERT_GT(state.graph.nodes.size(), node_count);
    for (int const id : ids)
    {
        EXPECT_EQ(target_of(state.graph, static_cast<std::size_t>(id)), static_cast<int>(node_count))
            << "target of " << id;
    }
    expect_accepted(state, ids);
    expect_retired(state, ids);
}
}
