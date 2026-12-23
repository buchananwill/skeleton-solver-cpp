#include "exterior_graph.h"
#include "graph_edits.h"
#include "layer_link_slots.h"
#include "layer_links.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::ring_direction;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_member;

using ring_member_number = skeleton_solver::strong_value<struct ring_member_number_tag, int>;
using expected_arc_number = skeleton_solver::strong_value<struct expected_arc_number_tag, int>;
using token_list = std::vector<int>;

struct arc_row
{
    std::string name;
    clockwise_parent_number born_clockwise_parent;
    ring_member_number member;
    expected_arc_number expected;
};

struct ring_soundness_row
{
    std::string name;
    widdershins_parent_number second_widdershins_parent;
    token_list expected;
};

void check_arc_worked_square_gap();
void check_arc_of_a_token_that_is_not_pending();
void check_arc(arc_row const& row);
void check_arc_crosses_loops_for_one_step();
void check_arc_stops_at_a_member_that_is_not_live();
void check_arc_of_a_broken_ring();
void check_arc_stops_at_a_birth_that_is_born();
void check_closed_pair_of_births_at_one_node();
void check_closed_two_nodes_are_born();
void check_closed_ring_with_a_live_bisector_is_born();
void check_closed_broken_orbit_is_not_whole();
void check_closed_rings_in_creation_order();
void check_closed_a_birth_that_is_born_is_no_member();
void check_droppable_unlinked_candidates_go();
void check_droppable_run_whose_bounds_meet_goes();
void check_droppable_run_whose_bounds_do_not_meet_stays();
void check_droppable_run_goes_whole_in_ring_order();
void check_droppable_whole_ring(ring_soundness_row const& row);
void check_droppable_run_between_neighbours_that_are_not_live_goes();
void check_droppable_run_before_a_neighbour_that_is_not_live_goes();
void check_droppable_run_before_a_birth_that_is_born_goes();
void check_droppable_pending_candidates_follow_the_others_once();
void check_absent_links_read_as_none();
[[nodiscard]] token_list list_tokens(std::vector<birth_token> const& tokens);
[[nodiscard]] token_list list_droppable(solver_state const& state, layer_links const& layer,
                                        token_list const& candidates);
[[nodiscard]] hand_birth make_ring_birth(clockwise_number clockwise, widdershins_number widdershins, int source);
[[nodiscard]] layer_links make_birth_after_four_layer(solver_state& state, ring_member_number outer);
// 55's worked gap's birth between 7 and 6, with parents 1 and 3.
[[nodiscard]] layer_links make_worked_gap_birth_layer();

void add_layer_link_partition_rows()
{
    add_test("skeleton.solve_stages.layer_links.arc.worked_square_gap", check_arc_worked_square_gap);
    add_test("skeleton.solve_stages.layer_links.arc.is_zero_for_a_token_that_is_not_pending",
             check_arc_of_a_token_that_is_not_pending);
    std::vector<arc_row> const arc_rows{{.name = "wraps_round_the_loop",
                                         .born_clockwise_parent = clockwise_parent_number{3},
                                         .member = ring_member_number{4},
                                         .expected = expected_arc_number{1}},
                                        {.name = "same_parent_is_no_step",
                                         .born_clockwise_parent = clockwise_parent_number{1},
                                         .member = ring_member_number{5},
                                         .expected = expected_arc_number{0}},
                                        {.name = "almost_a_lap",
                                         .born_clockwise_parent = clockwise_parent_number{0},
                                         .member = ring_member_number{7},
                                         .expected = expected_arc_number{3}},
                                        {.name = "two_steps",
                                         .born_clockwise_parent = clockwise_parent_number{2},
                                         .member = ring_member_number{4},
                                         .expected = expected_arc_number{2}}};
    for (arc_row const& row : arc_rows)
    {
        add_test("skeleton.solve_stages.layer_links.arc.steps." + row.name, [row] { check_arc(row); });
    }
    add_test("skeleton.solve_stages.layer_links.arc.crosses_loops_for_one_step", check_arc_crosses_loops_for_one_step);
    add_test("skeleton.solve_stages.layer_links.arc.stops_at_a_member_that_is_not_live",
             check_arc_stops_at_a_member_that_is_not_live);
    add_test("skeleton.solve_stages.layer_links.arc.broken_ring_gives_what_it_walked", check_arc_of_a_broken_ring);
    add_test("skeleton.solve_stages.layer_links.closed.pair_of_births_at_one_node",
             check_closed_pair_of_births_at_one_node);
    add_test("skeleton.solve_stages.layer_links.closed.two_nodes_are_born", check_closed_two_nodes_are_born);
    add_test("skeleton.solve_stages.layer_links.closed.ring_with_a_live_bisector_is_born",
             check_closed_ring_with_a_live_bisector_is_born);
    add_test("skeleton.solve_stages.layer_links.closed.broken_orbit_is_not_whole",
             check_closed_broken_orbit_is_not_whole);
    add_test("skeleton.solve_stages.layer_links.closed.rings_in_creation_order", check_closed_rings_in_creation_order);
    add_test("skeleton.solve_stages.layer_links.closed.a_birth_that_is_born_is_no_member",
             check_closed_a_birth_that_is_born_is_no_member);
    add_test("skeleton.solve_stages.layer_links.droppable.unlinked_candidates_go",
             check_droppable_unlinked_candidates_go);
    add_test("skeleton.solve_stages.layer_links.droppable.run_whose_bounds_meet_goes",
             check_droppable_run_whose_bounds_meet_goes);
    add_test("skeleton.solve_stages.layer_links.droppable.run_whose_bounds_do_not_meet_stays",
             check_droppable_run_whose_bounds_do_not_meet_stays);
    add_test("skeleton.solve_stages.layer_links.droppable.run_goes_whole_in_ring_order",
             check_droppable_run_goes_whole_in_ring_order);
    std::vector<ring_soundness_row> const ring_rows{
        {.name = "sound_ring_goes", .second_widdershins_parent = widdershins_parent_number{1}, .expected = {1, 0}},
        {.name = "unsound_ring_stays", .second_widdershins_parent = widdershins_parent_number{3}, .expected = {}}};
    for (ring_soundness_row const& row : ring_rows)
    {
        add_test("skeleton.solve_stages.layer_links.droppable.whole_ring." + row.name,
                 [row] { check_droppable_whole_ring(row); });
    }
    add_test("skeleton.solve_stages.layer_links.droppable.run_between_neighbours_that_are_not_live_goes",
             check_droppable_run_between_neighbours_that_are_not_live_goes);
    add_test("skeleton.solve_stages.layer_links.arc.stops_at_a_birth_that_is_born",
             check_arc_stops_at_a_birth_that_is_born);
    add_test("skeleton.solve_stages.layer_links.droppable.run_before_a_neighbour_that_is_not_live_goes",
             check_droppable_run_before_a_neighbour_that_is_not_live_goes);
    add_test("skeleton.solve_stages.layer_links.droppable.run_before_a_birth_that_is_born_goes",
             check_droppable_run_before_a_birth_that_is_born_goes);
    add_test("skeleton.solve_stages.layer_links.droppable.pending_candidates_follow_the_others_once",
             check_droppable_pending_candidates_follow_the_others_once);
    add_test("skeleton.solve_stages.layer_links.read.absent_links_read_as_none", check_absent_links_read_as_none);
}

token_list list_tokens(std::vector<birth_token> const& tokens)
{
    token_list listed;
    std::ranges::transform(tokens, std::back_inserter(listed), [](birth_token token) { return token.value; });
    return listed;
}

token_list list_droppable(solver_state const& state, layer_links const& layer, token_list const& candidates)
{
    std::vector<birth_token> tokens;
    std::ranges::transform(candidates, std::back_inserter(tokens), [](int index) { return birth_token{index}; });
    return list_tokens(skeleton_solver::detail::find_droppable_births(state, layer, tokens));
}

hand_birth make_ring_birth(clockwise_number clockwise, widdershins_number widdershins, int source)
{
    return hand_birth{.clockwise_parent = clockwise_parent_number{0},
                      .widdershins_parent = widdershins_parent_number{0},
                      .clockwise = clockwise,
                      .widdershins = widdershins,
                      .source = source};
}

// A birth between 4 and `outer` on the square's ring, 4's clockwise link and the outer one's widdershins link running
// through it. 4's clockwise parent is 0, and the widdershins parent of 5 is 0 and of 6 is 1.
layer_links make_birth_after_four_layer(solver_state& state, ring_member_number outer)
{
    set_links(state, edge_id{4}, clockwise_number{to_token_number(0)}, widdershins_number{7});
    set_links(state, edge_id{outer.value}, clockwise_number{outer.value + 1}, widdershins_number{to_token_number(0)});
    return make_layer({make_ring_birth(clockwise_number{outer.value}, widdershins_number{4}, 0)});
}

layer_links make_worked_gap_birth_layer()
{
    return make_layer({{.clockwise_parent = clockwise_parent_number{1},
                        .widdershins_parent = widdershins_parent_number{3},
                        .clockwise = clockwise_number{6},
                        .widdershins = widdershins_number{7}}});
}

// 55's worked gap leaves the birth between 7 and 6 with parents 1 and 3: the arc round 6 and 7 is 1 and 1.
void check_arc_worked_square_gap()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{7}, clockwise_number{to_token_number(0)}, widdershins_number{6});
    set_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(0)});
    layer_links const layer = make_worked_gap_birth_layer();
    EXPECT_EQ(skeleton_solver::detail::measure_partition_arc(state, layer, birth_token{0}), 2);
}

// A birth that was born, or that the layer never held, has no arc.
void check_arc_of_a_token_that_is_not_pending()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{7}, clockwise_number{to_token_number(0)}, widdershins_number{6});
    layer_links layer = make_worked_gap_birth_layer();
    layer.births[0].is_pending = false;
    EXPECT_EQ(skeleton_solver::detail::measure_partition_arc(state, layer, birth_token{0}), 0);
    EXPECT_EQ(skeleton_solver::detail::measure_partition_arc(state, layer, birth_token{9}), 0);
}

// A birth and one bisector of the square make a ring of two: the arc is the clockwise steps from the birth's parent to
// the bisector's, the bisector 4 + n having clockwise parent n.
void check_arc(arc_row const& row)
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{row.member.value}, clockwise_number{to_token_number(0)},
              widdershins_number{to_token_number(0)});
    layer_links const layer = make_layer({{.clockwise_parent = row.born_clockwise_parent,
                                           .widdershins_parent = widdershins_parent_number{0},
                                           .clockwise = clockwise_number{row.member.value},
                                           .widdershins = widdershins_number{row.member.value}}});
    EXPECT_EQ(skeleton_solver::detail::measure_partition_arc(state, layer, birth_token{0}), row.expected.value);
}

// On the holed boundary the birth's parent 1 is in the outline, bisector 10's parent 2 is too, and bisector 13's
// parent 5 is in the hole: a step across two loops counts as one, so the arc is 1 and 1.
void check_arc_crosses_loops_for_one_step()
{
    solver_state state = make_linked_holed_state();
    set_links(state, edge_id{10}, clockwise_number{13}, widdershins_number{to_token_number(0)});
    set_links(state, edge_id{13}, clockwise_number{to_token_number(0)}, widdershins_number{10});
    layer_links const layer = make_layer({{.clockwise_parent = clockwise_parent_number{1},
                                           .widdershins_parent = widdershins_parent_number{0},
                                           .clockwise = clockwise_number{10},
                                           .widdershins = widdershins_number{13}}});
    EXPECT_EQ(skeleton_solver::detail::measure_partition_arc(state, layer, birth_token{0}), 2);
}

// The ring runs through 6 to 7, which has been accepted: the arc is what was summed before it, 1.
void check_arc_stops_at_a_member_that_is_not_live()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(0)});
    set_links(state, edge_id{7}, clockwise_number{to_token_number(0)}, widdershins_number{6});
    skeleton_solver::detail::accept_edges(state, make_edge_ids({7}));
    layer_links const layer = make_worked_gap_birth_layer();
    EXPECT_EQ(skeleton_solver::detail::measure_partition_arc(state, layer, birth_token{0}), 1);
}

// A ring that does not close gives what it walks: 6's clockwise link is absent, so the sum stops after one step.
void check_arc_of_a_broken_ring()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{6}, clockwise_number{-1}, widdershins_number{to_token_number(0)});
    layer_links const layer = make_worked_gap_birth_layer();
    EXPECT_EQ(skeleton_solver::detail::measure_partition_arc(state, layer, birth_token{0}), 1);
}

// The residue of a pairwise vertex event: two births with each other's links, both sourced at node 0.
void check_closed_pair_of_births_at_one_node()
{
    solver_state const state = make_linked_square_state();
    layer_links const layer =
        make_layer({make_ring_birth(clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(1)}, 0),
                    make_ring_birth(clockwise_number{to_token_number(0)}, widdershins_number{to_token_number(0)}, 0)});
    EXPECT_EQ(list_tokens(skeleton_solver::detail::find_births_closed_at_one_node(state, layer)), (token_list{0, 1}));
}

void check_closed_two_nodes_are_born()
{
    solver_state const state = make_linked_square_state();
    layer_links const layer =
        make_layer({make_ring_birth(clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(1)}, 0),
                    make_ring_birth(clockwise_number{to_token_number(0)}, widdershins_number{to_token_number(0)}, 1)});
    EXPECT_TRUE(skeleton_solver::detail::find_births_closed_at_one_node(state, layer).empty());
}

// A ring that holds a live bisector is born as it is, though its births all come from one node.
void check_closed_ring_with_a_live_bisector_is_born()
{
    solver_state const state = make_linked_square_state();
    layer_links const layer =
        make_layer({make_ring_birth(clockwise_number{6}, widdershins_number{to_token_number(1)}, 0),
                    make_ring_birth(clockwise_number{to_token_number(0)}, widdershins_number{to_token_number(0)}, 0)});
    EXPECT_TRUE(skeleton_solver::detail::find_births_closed_at_one_node(state, layer).empty());
}

// The orbit of the first birth ends at an absent link, not back at the birth: the ring is not whole.
void check_closed_broken_orbit_is_not_whole()
{
    solver_state const state = make_linked_square_state();
    layer_links const layer =
        make_layer({make_ring_birth(clockwise_number{to_token_number(1)}, widdershins_number{-1}, 0),
                    make_ring_birth(clockwise_number{-1}, widdershins_number{to_token_number(0)}, 0)});
    EXPECT_TRUE(skeleton_solver::detail::find_births_closed_at_one_node(state, layer).empty());
}

// Rings are taken from the earliest birth, each ring in its clockwise order, and a ring of one is a ring. The births 2,
// 3 and 4 stand in a ring that runs 2, 4, 3 clockwise, so its order is not the creation order.
void check_closed_rings_in_creation_order()
{
    solver_state const state = make_linked_square_state();
    layer_links const layer =
        make_layer({make_ring_birth(clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(1)}, 0),
                    make_ring_birth(clockwise_number{to_token_number(0)}, widdershins_number{to_token_number(0)}, 0),
                    make_ring_birth(clockwise_number{to_token_number(4)}, widdershins_number{to_token_number(3)}, 3),
                    make_ring_birth(clockwise_number{to_token_number(2)}, widdershins_number{to_token_number(4)}, 3),
                    make_ring_birth(clockwise_number{to_token_number(3)}, widdershins_number{to_token_number(2)}, 3),
                    make_ring_birth(clockwise_number{to_token_number(5)}, widdershins_number{to_token_number(5)}, 2)});
    EXPECT_EQ(list_tokens(skeleton_solver::detail::find_births_closed_at_one_node(state, layer)),
              (token_list{0, 1, 2, 4, 3, 5}));
}

// A birth that has been born is no member of a ring of pending births, so its neighbour's ring is not whole.
void check_closed_a_birth_that_is_born_is_no_member()
{
    solver_state const state = make_linked_square_state();
    layer_links layer =
        make_layer({make_ring_birth(clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(1)}, 0),
                    make_ring_birth(clockwise_number{to_token_number(0)}, widdershins_number{to_token_number(0)}, 0)});
    layer.births[0].is_pending = false;
    EXPECT_TRUE(skeleton_solver::detail::find_births_closed_at_one_node(state, layer).empty());
}

// A candidate that has been born, or that the layer never held, changes no link by going unborn.
void check_droppable_unlinked_candidates_go()
{
    solver_state const state = make_linked_square_state();
    layer_links layer = make_layer({make_ring_birth(clockwise_number{6}, widdershins_number{4}, 0)});
    layer.births[0].is_pending = false;
    EXPECT_EQ(list_droppable(state, layer, {0, 7}), (token_list{0, 7}));
}

// The birth stands between 4, whose clockwise parent is 0, and 5, whose widdershins parent is 0: the parents meet.
void check_droppable_run_whose_bounds_meet_goes()
{
    solver_state state = make_linked_square_state();
    layer_links const layer = make_birth_after_four_layer(state, ring_member_number{5});
    EXPECT_EQ(list_droppable(state, layer, {0}), (token_list{0}));
}

// Between 4 and 6, whose widdershins parent is 1, they do not.
void check_droppable_run_whose_bounds_do_not_meet_stays()
{
    solver_state state = make_linked_square_state();
    layer_links const layer = make_birth_after_four_layer(state, ring_member_number{6});
    EXPECT_TRUE(list_droppable(state, layer, {0}).empty());
}

// The births 0 and 1 stand in that order between 4 and 5. Asked for 1 then 0, the run is still taken whole and in ring
// order.
void check_droppable_run_goes_whole_in_ring_order()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{to_token_number(0)}, widdershins_number{7});
    set_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{to_token_number(1)});
    layer_links const layer =
        make_layer({make_ring_birth(clockwise_number{to_token_number(1)}, widdershins_number{4}, 0),
                    make_ring_birth(clockwise_number{5}, widdershins_number{to_token_number(0)}, 0)});
    EXPECT_EQ(list_droppable(state, layer, {1, 0}), (token_list{0, 1}));
}

// A whole ring of candidates goes where it is sound by W2 itself: each birth's clockwise parent is the other's
// widdershins parent. It is taken from the first reached widdershins.
void check_droppable_whole_ring(ring_soundness_row const& row)
{
    solver_state const state = make_linked_square_state();
    layer_links const layer = make_layer({{.clockwise_parent = clockwise_parent_number{1},
                                           .widdershins_parent = widdershins_parent_number{2},
                                           .clockwise = clockwise_number{to_token_number(1)},
                                           .widdershins = widdershins_number{to_token_number(1)}},
                                          {.clockwise_parent = clockwise_parent_number{2},
                                           .widdershins_parent = row.second_widdershins_parent,
                                           .clockwise = clockwise_number{to_token_number(0)},
                                           .widdershins = widdershins_number{to_token_number(0)}}});
    EXPECT_EQ(list_droppable(state, layer, {0, 1}), row.expected);
}

// 4 has been accepted, so the run's widdershins bound is neither live nor pending and the links are already broken
// there: the birth may go though 4's and 6's parents do not meet.
void check_droppable_run_between_neighbours_that_are_not_live_goes()
{
    solver_state state = make_linked_square_state();
    layer_links const layer = make_birth_after_four_layer(state, ring_member_number{6});
    skeleton_solver::detail::accept_edges(state, make_edge_ids({4}));
    EXPECT_EQ(list_droppable(state, layer, {0}), (token_list{0}));
}

// A ring that runs through a birth that has been born stops the arc there, though that birth's own links run on: the
// walk is of pending births and live bisectors.
void check_arc_stops_at_a_birth_that_is_born()
{
    solver_state const state = make_linked_square_state();
    layer_links layer = make_layer({{.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{to_token_number(1)},
                                     .widdershins = widdershins_number{7}},
                                    {.clockwise_parent = clockwise_parent_number{3},
                                     .widdershins_parent = widdershins_parent_number{0},
                                     .clockwise = clockwise_number{6},
                                     .widdershins = widdershins_number{to_token_number(0)}}});
    layer.births[1].is_pending = false;
    EXPECT_EQ(skeleton_solver::detail::measure_partition_arc(state, layer, birth_token{0}), 0);
}

// Between 4 and 6 the parents do not meet, but 6 has been accepted, so the run's clockwise bound is neither live nor
// pending and the birth may go.
void check_droppable_run_before_a_neighbour_that_is_not_live_goes()
{
    solver_state state = make_linked_square_state();
    layer_links const layer = make_birth_after_four_layer(state, ring_member_number{6});
    skeleton_solver::detail::accept_edges(state, make_edge_ids({6}));
    EXPECT_EQ(list_droppable(state, layer, {0}), (token_list{0}));
}

// The run's clockwise bound is a birth that has been born, which is neither live nor pending: the birth may go though
// that birth's widdershins parent 3 is not the clockwise parent 0 of 4.
void check_droppable_run_before_a_birth_that_is_born_goes()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{to_token_number(0)}, widdershins_number{7});
    layer_links layer = make_layer({make_ring_birth(clockwise_number{to_token_number(1)}, widdershins_number{4}, 0),
                                    {.clockwise_parent = clockwise_parent_number{0},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{6},
                                     .widdershins = widdershins_number{to_token_number(0)}}});
    layer.births[1].is_pending = false;
    EXPECT_EQ(list_droppable(state, layer, {0}), (token_list{0}));
}

// The candidates 0, 7, 0, 7: 7 names no birth and is listed first, then the pending 0 once, as its run goes.
void check_droppable_pending_candidates_follow_the_others_once()
{
    solver_state state = make_linked_square_state();
    layer_links const layer = make_birth_after_four_layer(state, ring_member_number{5});
    EXPECT_EQ(list_droppable(state, layer, {0, 7, 0, 7}), (token_list{7, 0}));
}

// A birth that has been born, a token the layer never held, an id of -1 and one past the slots have no link on either
// side, though the born birth still holds its own.
void check_absent_links_read_as_none()
{
    solver_state const state = make_linked_square_state();
    layer_links layer = make_worked_gap_birth_layer();
    layer.births[0].is_pending = false;
    std::vector<wavefront_member> const holders{wavefront_member{birth_token{0}}, wavefront_member{birth_token{9}},
                                                wavefront_member{edge_id{-1}}, wavefront_member{edge_id{99}}};
    for (ring_direction const side : {ring_direction::clockwise, ring_direction::widdershins})
    {
        for (std::size_t at = 0; at < holders.size(); ++at)
        {
            std::optional<wavefront_member> const link = skeleton_solver::detail::read_neighbour(
                state, layer, skeleton_solver::detail::neighbour_slot{.holder = holders[at], .side = side});
            EXPECT_FALSE(link.has_value()) << "holder " << at << ", side " << static_cast<int>(side);
        }
    }
}
}
