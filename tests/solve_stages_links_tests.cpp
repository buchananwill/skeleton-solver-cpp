#include "collision_event.h"
#include "edge_queries.h"
#include "graph_edits.h"
#include "orbit.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wavefront_link_types.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::colliding_edges;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_member;
using skeleton_solver::detail::wavefront_ring;
using skeleton_solver::detail::wavefront_segment;

struct orbit_step
{
    int from;
    int to;
};

struct orbit_row
{
    std::string name;
    std::vector<orbit_step> steps;
    int start;
    std::vector<int> expected;
};

struct guard_row
{
    std::string name;
    int from;
    int to;
    bool is_expected_refused;
};

void check_first_rings_square();
void check_first_rings_wrap_per_loop();
void check_rings_of_two();
void check_retire_empties_both_slots();
void check_orbit(orbit_row const& row);
[[nodiscard]] std::optional<wavefront_member> follow_orbit_step(std::vector<orbit_step> const& steps,
                                                                wavefront_member member);
[[nodiscard]] std::array<int, 2> list_sides(std::optional<skeleton_solver::detail::collapse_sides> const& sides);
void check_rings_from_each_id();
void check_rings_among_leave_members_out();
void check_token_ends_ring();
void check_token_equals_no_id();
void check_token_breaks_segment();
void check_segments_ascend_with_link();
void check_guard(guard_row const& row);
void check_token_never_refuses();
void check_face_closed();
void check_face_closed_without_bisectors();
void check_collapse_sides();
void check_neighbours();

[[nodiscard]] std::vector<edge_id> make_link_ids(std::vector<int> const& numbers);
[[nodiscard]] colliding_edges make_link_pair(int instigator, int target);
[[nodiscard]] std::vector<std::vector<int>> list_rings(std::vector<wavefront_ring> const& rings);
void expect_only_wavefront_changed(solver_state const& before, solver_state const& after);
void expect_links(solver_state const& state, int id, int clockwise, int widdershins);
[[nodiscard]] std::vector<std::array<int, 2>> list_segments(solver_state const& state, int wall);

void add_links_rows()
{
    add_test("skeleton.solve_stages.links.first_rings_square", check_first_rings_square);
    add_test("skeleton.solve_stages.links.first_rings_wrap_per_loop", check_first_rings_wrap_per_loop);
    add_test("skeleton.solve_stages.links.rings_of_two", check_rings_of_two);
    add_test("skeleton.solve_stages.links.retire_empties_both_slots", check_retire_empties_both_slots);
    std::vector<orbit_row> const orbit_rows{
        {.name = "stops_before_start",
         .steps = {{.from = 1, .to = 2}, {.from = 2, .to = 3}, {.from = 3, .to = 1}},
         .start = 1,
         .expected = {2, 3}},
        {.name = "stops_before_a_repeat",
         .steps = {{.from = 1, .to = 2}, {.from = 2, .to = 3}, {.from = 3, .to = 2}},
         .start = 1,
         .expected = {2, 3}},
        {.name = "stops_at_absent_link",
         .steps = {{.from = 1, .to = 2}, {.from = 2, .to = -1}},
         .start = 1,
         .expected = {2}},
        {.name = "empty_at_absent_start", .steps = {}, .start = 1, .expected = {}},
        {.name = "empty_at_self_link", .steps = {{.from = 1, .to = 1}}, .start = 1, .expected = {}},
        {.name = "token_differs_from_its_id",
         .steps = {{.from = 0, .to = -2}, {.from = -2, .to = 1}, {.from = 1, .to = 0}},
         .start = 0,
         .expected = {-2, 1}}};
    for (orbit_row const& row : orbit_rows)
    {
        add_test("skeleton.solve_stages.links.orbit." + row.name, [row] { check_orbit(row); });
    }
    add_test("skeleton.solve_stages.links.rings_from_each_id", check_rings_from_each_id);
    add_test("skeleton.solve_stages.links.rings_among_leave_members_out", check_rings_among_leave_members_out);
    add_test("skeleton.solve_stages.links.token_ends_ring", check_token_ends_ring);
    add_test("skeleton.solve_stages.links.token_equals_no_id", check_token_equals_no_id);
    add_test("skeleton.solve_stages.links.token_breaks_segment", check_token_breaks_segment);
    add_test("skeleton.solve_stages.links.segments_ascend_with_link", check_segments_ascend_with_link);
    std::vector<guard_row> const guard_rows{
        {.name = "refuses_from_instigator", .from = 5, .to = 7, .is_expected_refused = true},
        {.name = "refuses_from_clockwise_neighbour", .from = 6, .to = 7, .is_expected_refused = true},
        {.name = "refuses_to_instigator", .from = 7, .to = 5, .is_expected_refused = true},
        {.name = "refuses_to_widdershins_neighbour", .from = 7, .to = 4, .is_expected_refused = true},
        {.name = "passes_from_widdershins_neighbour", .from = 4, .to = 7, .is_expected_refused = false},
        {.name = "passes_to_clockwise_neighbour", .from = 7, .to = 6, .is_expected_refused = false},
        {.name = "passes_unrelated_segment", .from = 7, .to = 7, .is_expected_refused = false}};
    for (guard_row const& row : guard_rows)
    {
        add_test("skeleton.solve_stages.links.guard." + row.name, [row] { check_guard(row); });
    }
    add_test("skeleton.solve_stages.links.guard.token_never_refuses", check_token_never_refuses);
    add_test("skeleton.solve_stages.links.face_closed", check_face_closed);
    add_test("skeleton.solve_stages.links.face_closed_without_bisectors", check_face_closed_without_bisectors);
    add_test("skeleton.solve_stages.links.collapse_sides", check_collapse_sides);
    add_test("skeleton.solve_stages.links.neighbours", check_neighbours);
}

std::vector<edge_id> make_link_ids(std::vector<int> const& numbers)
{
    std::vector<edge_id> ids;
    for (int const number : numbers)
    {
        ids.push_back(edge_id{number});
    }
    return ids;
}

colliding_edges make_link_pair(int instigator, int target)
{
    return colliding_edges{.instigator = skeleton_solver::detail::instigator_id{edge_id{instigator}},
                           .target = skeleton_solver::detail::collision_target_id{edge_id{target}}};
}

std::vector<std::vector<int>> list_rings(std::vector<wavefront_ring> const& rings)
{
    std::vector<std::vector<int>> listed;
    for (wavefront_ring const& ring : rings)
    {
        listed.push_back(list_ids(ring.value));
    }
    return listed;
}

void expect_only_wavefront_changed(solver_state const& before, solver_state const& after)
{
    expect_same_graph(after.graph, before.graph);
    EXPECT_EQ(after.accepted, before.accepted);
    EXPECT_TRUE(after.memo.events.empty());
    EXPECT_TRUE(after.step_members.empty());
    EXPECT_TRUE(after.diagnostics.empty());
}

void expect_links(solver_state const& state, int id, int clockwise, int widdershins)
{
    auto const& slot = state.wavefront[static_cast<std::size_t>(id)];
    EXPECT_EQ(number_link(slot.clockwise.value), clockwise) << "clockwise link of " << id;
    EXPECT_EQ(number_link(slot.widdershins.value), widdershins) << "widdershins link of " << id;
}

// Events 2's square: 4's parents are walls 0 and 3, its neighbours 5 and 7, and 5's widdershins parent is wall 0.
void check_first_rings_square()
{
    solver_state state = make_square_state_with_bisectors(0);
    add_first_bisectors(state, {3, 0, 1, 2});
    solver_state const before = state;
    skeleton_solver::detail::link_initial_rings(state, make_link_ids({4, 5, 6, 7}));
    EXPECT_EQ(skeleton_solver::detail::get_clockwise_parent(state.graph, edge_id{4}).value, 0);
    EXPECT_EQ(skeleton_solver::detail::get_widdershins_parent(state.graph, edge_id{4}).value, 3);
    EXPECT_EQ(skeleton_solver::detail::get_widdershins_parent(state.graph, edge_id{5}).value, 0);
    expect_links(state, 4, 5, 7);
    expect_links(state, 5, 6, 4);
    expect_links(state, 6, 7, 5);
    expect_links(state, 7, 4, 6);
    expect_links(state, 0, -1, -1);
    expect_only_wavefront_changed(before, state);
}

void check_first_rings_wrap_per_loop()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    add_first_bisectors(state, {3, 0, 1, 2, 7, 4, 5, 6});
    solver_state const before = state;
    skeleton_solver::detail::link_initial_rings(state, make_link_ids({8, 9, 10, 11, 12, 13, 14, 15}));
    expect_links(state, 8, 9, 11);
    expect_links(state, 11, 8, 10);
    expect_links(state, 12, 13, 15);
    expect_links(state, 15, 12, 14);
    expect_links(state, 13, 14, 12);
    expect_only_wavefront_changed(before, state);
}

// Two loops of two walls each: every bisector's two neighbours are the other one of its loop.
void check_rings_of_two()
{
    solver_state state = make_square_state_with_bisectors(0);
    state.graph.loops = {{.start = exterior_id{0}, .count = 2}, {.start = exterior_id{2}, .count = 2}};
    add_first_bisectors(state, {1, 0, 3, 2});
    skeleton_solver::detail::link_initial_rings(state, make_link_ids({4, 5, 6, 7}));
    expect_links(state, 4, 5, 5);
    expect_links(state, 5, 4, 4);
    expect_links(state, 6, 7, 7);
    expect_links(state, 7, 6, 6);
    skeleton_solver::detail::retire_bisectors(state, make_link_ids({4, 5}));
    expect_links(state, 4, -1, -1);
    expect_links(state, 5, -1, -1);
    expect_links(state, 6, 7, 7);
}

void check_retire_empties_both_slots()
{
    solver_state state = make_linked_square_state();
    solver_state const before = state;
    skeleton_solver::detail::retire_bisectors(state, make_link_ids({4, 6}));
    expect_links(state, 4, -1, -1);
    expect_links(state, 6, -1, -1);
    expect_links(state, 5, 6, 4);
    expect_links(state, 7, 4, 6);
    expect_only_wavefront_changed(before, state);
    skeleton_solver::detail::retire_bisectors(state, {});
    expect_links(state, 5, 6, 4);
}

void check_orbit(orbit_row const& row)
{
    auto const next = [&row](wavefront_member member) { return follow_orbit_step(row.steps, member); };
    std::vector<int> found;
    for (wavefront_member const& member : skeleton_solver::detail::find_orbit(next, make_member(row.start)))
    {
        found.push_back(number_link(member));
    }
    EXPECT_EQ(found, row.expected);
}

std::optional<wavefront_member> follow_orbit_step(std::vector<orbit_step> const& steps, wavefront_member member)
{
    for (orbit_step const& step : steps)
    {
        if (make_link(step.from) == member)
        {
            return make_link(step.to);
        }
    }
    return std::nullopt;
}

void check_rings_from_each_id()
{
    using rings_list = std::vector<std::vector<int>>;
    solver_state const square = make_linked_square_state();
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(square, make_link_ids({4}))), (rings_list{{4, 5, 6, 7}}));
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(square, make_link_ids({6, 4}))),
              (rings_list{{6, 7, 4, 5}}));
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(square, make_link_ids({4, 5, 6, 7}))),
              (rings_list{{4, 5, 6, 7}}));
    EXPECT_TRUE(skeleton_solver::detail::find_rings(square, {}).empty());
    solver_state const holed = make_linked_holed_state();
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(holed, make_link_ids({8, 12}))),
              (rings_list{{8, 9, 10, 11}, {12, 13, 14, 15}}));
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(holed, make_link_ids({13, 9}))),
              (rings_list{{13, 14, 15, 12}, {9, 10, 11, 8}}));
}

// Bisector 6 retired breaks the ring after 5: the ring from 4 runs to 6 and stops, and 7 starts a ring of its own.
void check_rings_among_leave_members_out()
{
    using rings_list = std::vector<std::vector<int>>;
    solver_state state = make_linked_square_state();
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings_among(state, make_link_ids({4, 6}))),
              (rings_list{{4, 6}}));
    skeleton_solver::detail::retire_bisectors(state, make_link_ids({6}));
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(state, make_link_ids({4, 5, 7}))),
              (rings_list{{4, 5, 6}, {7}}));
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings_among(state, make_link_ids({4, 5, 7}))),
              (rings_list{{4, 5}, {7}}));
}

void check_token_ends_ring()
{
    using rings_list = std::vector<std::vector<int>>;
    solver_state state = make_linked_square_state();
    set_links(state, 4, -2, 7);
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(state, make_link_ids({4, 5, 6, 7}))),
              (rings_list{{4}, {5, 6, 7}}));
}

// Token 0 is no edge 0, in a neighbour test, a collapse and the guard alike.
void check_token_equals_no_id()
{
    solver_state state = make_linked_square_state();
    set_links(state, 4, -2, 7);
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_link_pair(4, 0)));
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_link_pair(4, 5)));
    EXPECT_FALSE(skeleton_solver::detail::find_collapse_sides(state, make_link_pair(4, 0)).has_value());
}

void check_token_breaks_segment()
{
    solver_state state = make_linked_square_state();
    set_links(state, 4, -3, 7);
    auto const segments = skeleton_solver::detail::find_linked_segments(state, exterior_id{0});
    ASSERT_EQ(segments.size(), 1U);
    EXPECT_EQ(segments[0].from.value.value, 4);
    EXPECT_EQ(number_link(segments[0].to.value), -3);
}

// Three bisectors share wall 0 and their links run 4 to 6, 5 to 4: the segments still come in ascending id.
void check_segments_ascend_with_link()
{
    using segment_list = std::vector<std::array<int, 2>>;
    solver_state state = make_square_state_with_bisectors(3);
    set_links(state, 4, 6, -1);
    set_links(state, 5, 4, -1);
    set_links(state, 6, -1, -1);
    EXPECT_EQ(list_segments(state, 0), (segment_list{{4, 6}, {5, 4}, {6, -1}}));
    EXPECT_TRUE(list_segments(state, 3).empty());
    skeleton_solver::detail::accept_edges(state, make_link_ids({5}));
    EXPECT_EQ(list_segments(state, 0), (segment_list{{4, 6}, {6, -1}}));
}

std::vector<std::array<int, 2>> list_segments(solver_state const& state, int wall)
{
    std::vector<std::array<int, 2>> listed;
    for (auto const& segment : skeleton_solver::detail::find_linked_segments(state, exterior_id{wall}))
    {
        listed.push_back({segment.from.value.value, number_link(segment.to.value)});
    }
    return listed;
}

// The instigator is 5, whose clockwise neighbour is 6 and widdershins neighbour 4.
void check_guard(guard_row const& row)
{
    solver_state const state = make_linked_square_state();
    wavefront_segment const segment{.wall = exterior_id{1},
                                    .from = skeleton_solver::detail::segment_from_id{edge_id{row.from}},
                                    .to = skeleton_solver::detail::segment_to_id{edge_id{row.to}}};
    EXPECT_EQ(skeleton_solver::detail::is_refused_by_neighbours(
                  state, skeleton_solver::detail::instigator_id{edge_id{5}}, segment),
              row.is_expected_refused);
}

// A token 0 in a neighbour slot is not the wall edge 0, on either side of the guard.
void check_token_never_refuses()
{
    solver_state state = make_linked_square_state();
    set_links(state, 4, -2, -2);
    wavefront_segment const segment{.wall = exterior_id{0},
                                    .from = skeleton_solver::detail::segment_from_id{edge_id{0}},
                                    .to = skeleton_solver::detail::segment_to_id{edge_id{0}}};
    EXPECT_FALSE(skeleton_solver::detail::is_refused_by_neighbours(
        state, skeleton_solver::detail::instigator_id{edge_id{4}}, segment));
}

// Wall 0 is named by 4 as clockwise parent and by 5 as widdershins parent, and so on round the square.
void check_face_closed()
{
    solver_state state = make_linked_square_state();
    for (int wall = 0; wall < 4; ++wall)
    {
        EXPECT_FALSE(skeleton_solver::detail::is_face_closed(state, exterior_id{wall})) << "wall " << wall;
    }
    skeleton_solver::detail::accept_edges(state, make_link_ids({4, 5}));
    EXPECT_TRUE(skeleton_solver::detail::is_face_closed(state, exterior_id{0}));
    EXPECT_FALSE(skeleton_solver::detail::is_face_closed(state, exterior_id{1}));
    EXPECT_FALSE(skeleton_solver::detail::is_face_closed(state, exterior_id{3}));
}

void check_face_closed_without_bisectors()
{
    solver_state const state = make_square_state_with_bisectors(0);
    for (int wall = 0; wall < 4; ++wall)
    {
        EXPECT_TRUE(skeleton_solver::detail::is_face_closed(state, exterior_id{wall})) << "wall " << wall;
    }
}

void check_collapse_sides()
{
    using sides_list = std::array<int, 2>;
    solver_state const state = make_linked_square_state();
    EXPECT_EQ(list_sides(skeleton_solver::detail::find_collapse_sides(state, make_link_pair(4, 5))),
              (sides_list{4, 5}));
    EXPECT_EQ(list_sides(skeleton_solver::detail::find_collapse_sides(state, make_link_pair(5, 4))),
              (sides_list{4, 5}));
    EXPECT_EQ(list_sides(skeleton_solver::detail::find_collapse_sides(state, make_link_pair(4, 6))),
              (sides_list{-1, -1}));
}

std::array<int, 2> list_sides(std::optional<skeleton_solver::detail::collapse_sides> const& sides)
{
    if (!sides.has_value())
    {
        return {-1, -1};
    }
    return {sides->widdershins.value.value, sides->clockwise.value.value};
}

void check_neighbours()
{
    solver_state const state = make_linked_square_state();
    EXPECT_TRUE(skeleton_solver::detail::are_neighbours(state, make_link_pair(4, 5)));
    EXPECT_TRUE(skeleton_solver::detail::are_neighbours(state, make_link_pair(5, 4)));
    EXPECT_TRUE(skeleton_solver::detail::are_neighbours(state, make_link_pair(4, 7)));
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_link_pair(4, 6)));
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_link_pair(6, 4)));
}
}
