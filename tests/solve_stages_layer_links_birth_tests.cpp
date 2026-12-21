#include "bisection.h"
#include "collision_event.h"
#include "graph_edits.h"
#include "layer_links.h"
#include "solve_stages_checks.h"
#include "solve_stages_colliding_pair.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <array>
#include <map>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::bisection;
using skeleton_solver::detail::collapse_sides;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::merge_gap;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

using gap_last_number = skeleton_solver::strong_value<struct gap_last_number_tag, int>;
using gap_first_number = skeleton_solver::strong_value<struct gap_first_number_tag, int>;
using collider_widdershins_number = skeleton_solver::strong_value<struct collider_widdershins_number_tag, int>;
using collider_clockwise_number = skeleton_solver::strong_value<struct collider_clockwise_number_tag, int>;
using pair_instigator_number = skeleton_solver::strong_value<struct pair_instigator_number_tag, int>;
using pair_target_number = skeleton_solver::strong_value<struct pair_target_number_tag, int>;
using born_bisection_pair = std::array<bisection, 2>;

void check_gap_worked_square_run();
void check_gap_equal_births_stay_two();
void check_gap_ring_of_two();
void check_collapse_direction();
void check_collapse_non_adjacent_fails_before_any_change();
void check_collapse_ring_of_two();
void check_vertex_to_vertex_ring_of_four();
void check_vertex_to_vertex_ring_of_two();
void check_birth_replaces_token();
void check_birth_adjacent_births_take_each_others_ids();
void check_birth_self_neighbour_becomes_its_own_id();
void check_birth_not_pending_changes_nothing();
void check_stale_token_reads_as_this_layers_birth();
void check_stale_token_is_no_neighbour_in_a_collapse();
void check_stale_token_of_no_birth_is_not_written();
void check_settle_in_creation_order();
void check_settle_discards_the_records();

[[nodiscard]] merge_gap make_merge_gap(gap_last_number last, gap_first_number first, bisection born);
[[nodiscard]] collapse_sides make_collapse_sides(collider_widdershins_number widdershins,
                                                 collider_clockwise_number clockwise);
[[nodiscard]] skeleton_solver::detail::colliding_edges make_vertex_pair(pair_instigator_number instigator,
                                                                        pair_target_number target);
[[nodiscard]] bisection make_worked_bisection();

void add_layer_link_birth_rows()
{
    add_test("skeleton.solve_stages.layer_links.gap.worked_square_run", check_gap_worked_square_run);
    add_test("skeleton.solve_stages.layer_links.gap.equal_births_stay_two", check_gap_equal_births_stay_two);
    add_test("skeleton.solve_stages.layer_links.gap.ring_of_two", check_gap_ring_of_two);
    add_test("skeleton.solve_stages.layer_links.collapse.direction", check_collapse_direction);
    add_test("skeleton.solve_stages.layer_links.collapse.non_adjacent_fails_before_any_change",
             check_collapse_non_adjacent_fails_before_any_change);
    add_test("skeleton.solve_stages.layer_links.collapse.ring_of_two", check_collapse_ring_of_two);
    add_test("skeleton.solve_stages.layer_links.vertex_to_vertex.ring_of_four", check_vertex_to_vertex_ring_of_four);
    add_test("skeleton.solve_stages.layer_links.vertex_to_vertex.ring_of_two", check_vertex_to_vertex_ring_of_two);
    add_test("skeleton.solve_stages.layer_links.birth.replaces_token", check_birth_replaces_token);
    add_test("skeleton.solve_stages.layer_links.birth.adjacent_births_take_each_others_ids",
             check_birth_adjacent_births_take_each_others_ids);
    add_test("skeleton.solve_stages.layer_links.birth.self_neighbour_becomes_its_own_id",
             check_birth_self_neighbour_becomes_its_own_id);
    add_test("skeleton.solve_stages.layer_links.birth.not_pending_changes_nothing",
             check_birth_not_pending_changes_nothing);
    add_test("skeleton.solve_stages.layer_links.stale_token.reads_as_this_layers_birth",
             check_stale_token_reads_as_this_layers_birth);
    add_test("skeleton.solve_stages.layer_links.stale_token.is_no_neighbour_in_a_collapse",
             check_stale_token_is_no_neighbour_in_a_collapse);
    add_test("skeleton.solve_stages.layer_links.stale_token.of_no_birth_is_not_written",
             check_stale_token_of_no_birth_is_not_written);
    add_test("skeleton.solve_stages.layer_links.settle.in_creation_order", check_settle_in_creation_order);
    add_test("skeleton.solve_stages.layer_links.settle.discards_the_records", check_settle_discards_the_records);
}

merge_gap make_merge_gap(gap_last_number last, gap_first_number first, bisection born)
{
    return merge_gap{.last_arrival = skeleton_solver::detail::last_arrival_id{edge_id{last.value}},
                     .first_departure = skeleton_solver::detail::first_departure_id{edge_id{first.value}},
                     .clockwise_wall = born.clockwise_parent,
                     .widdershins_wall = born.widdershins_parent};
}

collapse_sides make_collapse_sides(collider_widdershins_number widdershins, collider_clockwise_number clockwise)
{
    return collapse_sides{.widdershins = skeleton_solver::detail::widdershins_collider_id{edge_id{widdershins.value}},
                          .clockwise = skeleton_solver::detail::clockwise_collider_id{edge_id{clockwise.value}}};
}

skeleton_solver::detail::colliding_edges make_vertex_pair(pair_instigator_number instigator, pair_target_number target)
{
    return make_colliding_pair(skeleton_solver::detail::instigator_id{edge_id{instigator.value}},
                               skeleton_solver::detail::collision_target_id{edge_id{target.value}});
}

// The bisection of 55's worked gap: clockwise parent 1 and widdershins parent 3.
bisection make_worked_bisection()
{
    return make_hand_bisection(clockwise_parent_number{1}, widdershins_parent_number{3});
}

// 55's worked gap: 4 and 5 of the square as one run, whose last arrival is 5 and first departure is 4.
void check_gap_worked_square_run()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    birth_token const token = skeleton_solver::detail::link_merge_gap(
        state, layer, make_merge_gap(gap_last_number{5}, gap_first_number{4}, make_worked_bisection()),
        make_worked_bisection());
    EXPECT_EQ(token.value, 0);
    ASSERT_EQ(layer.births.size(), 1U);
    EXPECT_TRUE(layer.births[0].is_pending);
    expect_birth_links(layer, birth_index{0}, clockwise_number{6}, widdershins_number{7});
    expect_birth_parents(layer, birth_index{0}, clockwise_parent_number{1}, widdershins_parent_number{3});
    expect_links(state, edge_id{7}, clockwise_number{token_number(0)}, widdershins_number{6});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{token_number(0)});
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{7});
    expect_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{4});
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{5, 0}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{4, 0}}));
    EXPECT_TRUE(layer.divisions.empty());
}

// Two births of one bisection are two: the second gap, on the run 6 and 7, reads the first birth's token at both ends.
void check_gap_equal_births_stay_two()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    birth_token const first = skeleton_solver::detail::link_merge_gap(
        state, layer, make_merge_gap(gap_last_number{5}, gap_first_number{4}, make_worked_bisection()),
        make_worked_bisection());
    birth_token const second = skeleton_solver::detail::link_merge_gap(
        state, layer, make_merge_gap(gap_last_number{7}, gap_first_number{6}, make_worked_bisection()),
        make_worked_bisection());
    EXPECT_EQ(first.value, 0);
    EXPECT_EQ(second.value, 1);
    ASSERT_EQ(layer.births.size(), 2U);
    expect_birth_parents(layer, birth_index{0}, clockwise_parent_number{1}, widdershins_parent_number{3});
    expect_birth_parents(layer, birth_index{1}, clockwise_parent_number{1}, widdershins_parent_number{3});
    expect_birth_links(layer, birth_index{1}, clockwise_number{token_number(0)}, widdershins_number{token_number(0)});
    expect_birth_links(layer, birth_index{0}, clockwise_number{token_number(1)}, widdershins_number{token_number(1)});
}

// A merge links before it retires, so on a ring of two the gap's bisector stands between the two on both sides.
void check_gap_ring_of_two()
{
    solver_state state = make_linked_square_state();
    link_ring(state, {4, 5});
    layer_links layer;
    birth_token const token = skeleton_solver::detail::link_merge_gap(
        state, layer, make_merge_gap(gap_last_number{5}, gap_first_number{4}, make_worked_bisection()),
        make_worked_bisection());
    EXPECT_EQ(token.value, 0);
    expect_birth_links(layer, birth_index{0}, clockwise_number{4}, widdershins_number{5});
    expect_links(state, edge_id{5}, clockwise_number{token_number(0)}, widdershins_number{4});
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{token_number(0)});
}

// 56: the gap runs from the clockwise collider round to the widdershins one, and the colliders are retired.
void check_collapse_direction()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    skeleton_solver::detail::step_result<birth_token> const result = skeleton_solver::detail::link_pair_collapse(
        state, layer, make_collapse_sides(collider_widdershins_number{4}, collider_clockwise_number{5}),
        make_worked_bisection());
    EXPECT_EQ(expect_value(result).value, 0);
    expect_birth_links(layer, birth_index{0}, clockwise_number{6}, widdershins_number{7});
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{7}, clockwise_number{token_number(0)}, widdershins_number{6});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{token_number(0)});
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{5, 0}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{4, 0}}));
}

// 56: where the widdershins collider's clockwise neighbour is not the other, the collapse fails, and neither the
// wavefront nor the layer has changed. Reversed sides and a skipped neighbour are both refused.
void check_collapse_non_adjacent_fails_before_any_change()
{
    for (collider_clockwise_number const clockwise : {collider_clockwise_number{4}, collider_clockwise_number{6}})
    {
        solver_state state = make_linked_square_state();
        layer_links layer;
        collider_widdershins_number const widdershins{clockwise.value == 4 ? 5 : 4};
        expect_failure(skeleton_solver::detail::link_pair_collapse(
                           state, layer, make_collapse_sides(widdershins, clockwise), make_worked_bisection()),
                       step_failure_kind::non_adjacent_collapse);
        expect_square_ring_unchanged(state);
        EXPECT_TRUE(layer.births.empty());
        EXPECT_TRUE(layer.clockwise_successors.value.empty());
        EXPECT_TRUE(layer.widdershins_successors.value.empty());
    }
}

// The colliders retire before the gap links, so on a ring of two the new bisector's neighbours are the retired pair.
void check_collapse_ring_of_two()
{
    solver_state state = make_linked_square_state();
    link_ring(state, {4, 5});
    layer_links layer;
    skeleton_solver::detail::step_result<birth_token> const result = skeleton_solver::detail::link_pair_collapse(
        state, layer, make_collapse_sides(collider_widdershins_number{4}, collider_clockwise_number{5}),
        make_worked_bisection());
    EXPECT_EQ(expect_value(result).value, 0);
    expect_birth_links(layer, birth_index{0}, clockwise_number{4}, widdershins_number{5});
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{token_number(0)});
    expect_links(state, edge_id{5}, clockwise_number{token_number(0)}, widdershins_number{-1});
}

// 57: the instigator 4 and the target 6, whose two gaps are both read before either retires.
void check_vertex_to_vertex_ring_of_four()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    born_bisection_pair const born{make_hand_bisection(clockwise_parent_number{0}, widdershins_parent_number{1}),
                                   make_hand_bisection(clockwise_parent_number{2}, widdershins_parent_number{3})};
    std::array<birth_token, 2> const tokens = skeleton_solver::detail::link_vertex_to_vertex(
        state, layer, make_vertex_pair(pair_instigator_number{4}, pair_target_number{6}), born);
    EXPECT_EQ(tokens[0].value, 0);
    EXPECT_EQ(tokens[1].value, 1);
    expect_birth_parents(layer, birth_index{0}, clockwise_parent_number{0}, widdershins_parent_number{1});
    expect_birth_parents(layer, birth_index{1}, clockwise_parent_number{2}, widdershins_parent_number{3});
    expect_birth_links(layer, birth_index{0}, clockwise_number{5}, widdershins_number{5});
    expect_birth_links(layer, birth_index{1}, clockwise_number{7}, widdershins_number{7});
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{6}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{5}, clockwise_number{token_number(0)}, widdershins_number{token_number(0)});
    expect_links(state, edge_id{7}, clockwise_number{token_number(1)}, widdershins_number{token_number(1)});
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{4, 0}, {6, 1}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{6, 0}, {4, 1}}));
}

void check_vertex_to_vertex_ring_of_two()
{
    solver_state state = make_linked_square_state();
    link_ring(state, {4, 5});
    layer_links layer;
    born_bisection_pair const born{make_hand_bisection(clockwise_parent_number{0}, widdershins_parent_number{0}),
                                   make_hand_bisection(clockwise_parent_number{1}, widdershins_parent_number{1})};
    std::array<birth_token, 2> const tokens = skeleton_solver::detail::link_vertex_to_vertex(
        state, layer, make_vertex_pair(pair_instigator_number{4}, pair_target_number{5}), born);
    EXPECT_EQ(tokens[0].value, 0);
    EXPECT_EQ(tokens[1].value, 1);
    expect_birth_links(layer, birth_index{0}, clockwise_number{5}, widdershins_number{4});
    expect_birth_links(layer, birth_index{1}, clockwise_number{4}, widdershins_number{5});
    expect_links(state, edge_id{4}, clockwise_number{token_number(0)}, widdershins_number{token_number(1)});
    expect_links(state, edge_id{5}, clockwise_number{token_number(1)}, widdershins_number{token_number(0)});
}

// The worked gap's birth becomes bisector 8: its links are the birth's, and both neighbours point at 8.
void check_birth_replaces_token()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    birth_token const token = skeleton_solver::detail::link_merge_gap(
        state, layer, make_merge_gap(gap_last_number{5}, gap_first_number{4}, make_worked_bisection()),
        make_worked_bisection());
    edge_id const born = add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
    ASSERT_EQ(born.value, 8);
    skeleton_solver::detail::link_birth(state, layer, token, born);
    EXPECT_FALSE(layer.births[0].is_pending);
    expect_links(state, edge_id{8}, clockwise_number{6}, widdershins_number{7});
    expect_links(state, edge_id{7}, clockwise_number{8}, widdershins_number{6});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{8});
}

// The births 0 and 1 stand between 7 and 6 in that order, and are born as 8 and 9 in turn.
void check_birth_adjacent_births_take_each_others_ids()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{7}, clockwise_number{token_number(0)}, widdershins_number{6});
    set_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{token_number(1)});
    layer_links layer = make_layer({{.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{token_number(1)},
                                     .widdershins = widdershins_number{7}},
                                    {.clockwise_parent = clockwise_parent_number{2},
                                     .widdershins_parent = widdershins_parent_number{1},
                                     .clockwise = clockwise_number{6},
                                     .widdershins = widdershins_number{token_number(0)}}});
    edge_id const first = add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
    edge_id const second = add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
    skeleton_solver::detail::link_birth(state, layer, birth_token{0}, first);
    expect_birth_links(layer, birth_index{1}, clockwise_number{6}, widdershins_number{8});
    skeleton_solver::detail::link_birth(state, layer, birth_token{1}, second);
    expect_links(state, edge_id{7}, clockwise_number{8}, widdershins_number{6});
    expect_links(state, edge_id{8}, clockwise_number{9}, widdershins_number{7});
    expect_links(state, edge_id{9}, clockwise_number{6}, widdershins_number{8});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{9});
}

// 61: a birth that is its own neighbour on both sides becomes a bisector that is its own neighbour, as the token leaves
// the pending births before the neighbours' links are written.
void check_birth_self_neighbour_becomes_its_own_id()
{
    solver_state state = make_linked_square_state();
    layer_links layer = make_layer({{.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{1},
                                     .clockwise = clockwise_number{token_number(0)},
                                     .widdershins = widdershins_number{token_number(0)}}});
    edge_id const born = add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
    skeleton_solver::detail::link_birth(state, layer, birth_token{0}, born);
    EXPECT_FALSE(layer.births[0].is_pending);
    expect_links(state, edge_id{8}, clockwise_number{8}, widdershins_number{8});
    expect_square_ring_unchanged(state);
}

// A token that has been born, or that this layer never held, is not linked again.
void check_birth_not_pending_changes_nothing()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    birth_token const token = skeleton_solver::detail::link_merge_gap(
        state, layer, make_merge_gap(gap_last_number{5}, gap_first_number{4}, make_worked_bisection()),
        make_worked_bisection());
    edge_id const first = add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
    edge_id const second = add_hand_bisector(state, make_vertex_zero_bisector(point(0.5, 0.5)));
    skeleton_solver::detail::link_birth(state, layer, token, first);
    skeleton_solver::detail::link_birth(state, layer, token, second);
    skeleton_solver::detail::link_birth(state, layer, birth_token{5}, second);
    expect_links(state, second, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, first, clockwise_number{6}, widdershins_number{7});
    expect_links(state, edge_id{7}, clockwise_number{8}, widdershins_number{6});
}

// Events 4: a token a failed layer left in 5's clockwise slot means this layer's birth 0 to a later layer, and that
// birth is the new one, so the write to the clockwise neighbour lands on the birth itself.
void check_stale_token_reads_as_this_layers_birth()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{5}, clockwise_number{token_number(0)}, widdershins_number{4});
    layer_links layer;
    birth_token const token = skeleton_solver::detail::link_merge_gap(
        state, layer, make_merge_gap(gap_last_number{5}, gap_first_number{4}, make_worked_bisection()),
        make_worked_bisection());
    EXPECT_EQ(token.value, 0);
    expect_birth_links(layer, birth_index{0}, clockwise_number{token_number(0)}, widdershins_number{token_number(0)});
    expect_links(state, edge_id{7}, clockwise_number{token_number(0)}, widdershins_number{6});
}

// A token is no id, and so no neighbour: the widdershins collider's clockwise slot holds a stale token.
void check_stale_token_is_no_neighbour_in_a_collapse()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{token_number(0)}, widdershins_number{7});
    layer_links layer;
    expect_failure(skeleton_solver::detail::link_pair_collapse(
                       state, layer, make_collapse_sides(collider_widdershins_number{4}, collider_clockwise_number{5}),
                       make_worked_bisection()),
                   step_failure_kind::non_adjacent_collapse);
    EXPECT_TRUE(layer.births.empty());
}

// A stale token that names no birth of this layer holds nothing to write: the neighbour beside it is still written.
void check_stale_token_of_no_birth_is_not_written()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{token_number(3)});
    layer_links layer;
    birth_token const token = skeleton_solver::detail::link_merge_gap(
        state, layer, make_merge_gap(gap_last_number{5}, gap_first_number{4}, make_worked_bisection()),
        make_worked_bisection());
    EXPECT_EQ(token.value, 0);
    expect_birth_links(layer, birth_index{0}, clockwise_number{6}, widdershins_number{token_number(3)});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{token_number(0)});
    ASSERT_EQ(layer.births.size(), 1U);
}

// 62: the births 0 to 2 stand between 4 and 7 in order. Each is spliced out reading the links the one before left, so
// 4's clockwise link runs 1, 2, then 7.
void check_settle_in_creation_order()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{token_number(0)}, widdershins_number{7});
    set_links(state, edge_id{7}, clockwise_number{4}, widdershins_number{token_number(2)});
    layer_links layer = make_layer({{.clockwise_parent = clockwise_parent_number{0},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{token_number(1)},
                                     .widdershins = widdershins_number{4}},
                                    {.clockwise_parent = clockwise_parent_number{0},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{token_number(2)},
                                     .widdershins = widdershins_number{token_number(0)}},
                                    {.clockwise_parent = clockwise_parent_number{0},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{7},
                                     .widdershins = widdershins_number{token_number(1)}}});
    skeleton_solver::detail::settle_layer(state, layer);
    expect_links(state, edge_id{4}, clockwise_number{7}, widdershins_number{7});
    expect_links(state, edge_id{7}, clockwise_number{4}, widdershins_number{4});
}

// Settling leaves the layer as it was created, so a later birth is the layer's first.
void check_settle_discards_the_records()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    birth_token const token = skeleton_solver::detail::link_merge_gap(
        state, layer, make_merge_gap(gap_last_number{5}, gap_first_number{4}, make_worked_bisection()),
        make_worked_bisection());
    EXPECT_EQ(token.value, 0);
    add_hand_division(layer, birth_index{0},
                      hand_division{.wall = skeleton_solver::exterior_id{3},
                                    .position = make_cut_position(),
                                    .after = birth_index{0}});
    skeleton_solver::detail::settle_layer(state, layer);
    EXPECT_TRUE(layer.births.empty());
    EXPECT_TRUE(layer.clockwise_successors.value.empty());
    EXPECT_TRUE(layer.widdershins_successors.value.empty());
    EXPECT_TRUE(layer.divisions.empty());
    expect_links(state, edge_id{7}, clockwise_number{6}, widdershins_number{6});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{7});
    birth_token const next = skeleton_solver::detail::link_merge_gap(
        state, layer, make_merge_gap(gap_last_number{5}, gap_first_number{4}, make_worked_bisection()),
        make_worked_bisection());
    EXPECT_EQ(next.value, 0);
}
}
