#include "boundary_checks.h"
#include "edge_queries.h"
#include "orbit.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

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
using skeleton_solver::exterior_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_member;
using skeleton_solver::detail::wavefront_ring;

using rings_list = std::vector<std::vector<int>>;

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

void check_first_rings_square();
void check_first_rings_wrap_per_loop();
void check_first_rings_follow_bisector_at_node();
void check_rings_of_two();
void check_retire_empties_both_slots();
void check_retire_skips_a_negative_id();
void check_orbit(orbit_row const& row);
[[nodiscard]] std::optional<wavefront_member> follow_orbit_step(std::vector<orbit_step> const& steps,
                                                                wavefront_member member);
void check_rings_from_each_id();
void check_rings_among_leave_members_out();
void check_token_ends_ring();
void check_negative_link_ends_ring();
void check_link_past_the_slots_ends_ring();
void check_rings_among_skip_a_member_past_the_slots();

[[nodiscard]] rings_list list_rings(std::vector<wavefront_ring> const& rings);
void expect_same_interior_edges(skeleton_solver::graph const& actual, skeleton_solver::graph const& expected);
void expect_only_wavefront_changed(solver_state const& before, solver_state const& after);

void add_link_ring_rows()
{
    add_test("skeleton.solve_stages.links.first_rings_square", check_first_rings_square);
    add_test("skeleton.solve_stages.links.first_rings_wrap_per_loop", check_first_rings_wrap_per_loop);
    add_test("skeleton.solve_stages.links.first_rings_follow_bisector_at_node",
             check_first_rings_follow_bisector_at_node);
    add_test("skeleton.solve_stages.links.rings_of_two", check_rings_of_two);
    add_test("skeleton.solve_stages.links.retire_empties_both_slots", check_retire_empties_both_slots);
    add_test("skeleton.solve_stages.links.retire_skips_a_negative_id", check_retire_skips_a_negative_id);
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
    add_test("skeleton.solve_stages.links.negative_link_ends_ring", check_negative_link_ends_ring);
    add_test("skeleton.solve_stages.links.link_past_the_slots_ends_ring", check_link_past_the_slots_ends_ring);
    add_test("skeleton.solve_stages.links.rings_among_skip_a_member_past_the_slots",
             check_rings_among_skip_a_member_past_the_slots);
}

rings_list list_rings(std::vector<wavefront_ring> const& rings)
{
    rings_list listed;
    std::ranges::transform(rings, std::back_inserter(listed),
                           [](wavefront_ring const& ring) { return list_ids(ring.value); });
    return listed;
}

void expect_same_interior_edges(skeleton_solver::graph const& actual, skeleton_solver::graph const& expected)
{
    ASSERT_EQ(actual.interior_edges.size(), expected.interior_edges.size());
    for (std::size_t index = 0; index < expected.interior_edges.size(); ++index)
    {
        skeleton_solver::interior_edge const& held = actual.interior_edges[index];
        skeleton_solver::interior_edge const& given = expected.interior_edges[index];
        EXPECT_EQ(held.edge_id.value, given.edge_id.value) << "interior edge " << index;
        EXPECT_EQ(held.clockwise_parent.value.value, given.clockwise_parent.value.value) << "interior edge " << index;
        EXPECT_EQ(held.widdershins_parent.value.value, given.widdershins_parent.value.value)
            << "interior edge " << index;
        expect_bits(held.length.value, given.length.value, "length");
        EXPECT_EQ(held.max_offset.has_value(), given.max_offset.has_value()) << "interior edge " << index;
        if (held.max_offset.has_value() && given.max_offset.has_value())
        {
            expect_bits(held.max_offset->value, given.max_offset->value, "max_offset");
        }
        EXPECT_EQ(held.culled, given.culled) << "interior edge " << index;
    }
}

void expect_only_wavefront_changed(solver_state const& before, solver_state const& after)
{
    expect_same_graph(after.graph, before.graph);
    expect_same_interior_edges(after.graph, before.graph);
    EXPECT_EQ(after.graph.exterior_weights, before.graph.exterior_weights);
    expect_same_table(after.graph.loops, before.graph.loops);
    expect_bits(after.tolerances.floor.value, before.tolerances.floor.value, "floor");
    expect_bits(after.tolerances.lane.value, before.tolerances.lane.value, "lane");
    expect_bits(after.tolerances.resolution.value, before.tolerances.resolution.value, "resolution");
    EXPECT_EQ(after.accepted, before.accepted);
    EXPECT_TRUE(after.memo.events.empty());
    EXPECT_TRUE(after.step_members.empty());
    EXPECT_TRUE(after.diagnostics.empty());
}

// Events 2's square: 4's parents are walls 0 and 3, its neighbours 5 and 7, and 5's widdershins parent is wall 0.
void check_first_rings_square()
{
    solver_state state = make_unlinked_square_state();
    solver_state const before = state;
    skeleton_solver::detail::link_initial_rings(state, make_edge_ids({4, 5, 6, 7}));
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{7});
    expect_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{4});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{5});
    expect_links(state, edge_id{7}, clockwise_number{4}, widdershins_number{6});
    expect_links(state, edge_id{0}, clockwise_number{-1}, widdershins_number{-1});
    for (int id = 4; id < 8; ++id)
    {
        int const next = number_link(state.wavefront[skeleton_solver::detail::to_slot(edge_id{id})].clockwise.value);
        ASSERT_GE(next, 4) << "clockwise link of " << id;
        EXPECT_EQ(skeleton_solver::detail::get_clockwise_parent(state.graph, edge_id{id}).value,
                  skeleton_solver::detail::get_widdershins_parent(state.graph, edge_id{next}).value)
            << "bisector " << id;
    }
    expect_only_wavefront_changed(before, state);
}

void check_first_rings_wrap_per_loop()
{
    solver_state state = make_unlinked_holed_state();
    solver_state const before = state;
    skeleton_solver::detail::link_initial_rings(state, make_edge_ids({8, 9, 10, 11, 12, 13, 14, 15}));
    expect_links(state, edge_id{8}, clockwise_number{9}, widdershins_number{11});
    expect_links(state, edge_id{11}, clockwise_number{8}, widdershins_number{10});
    expect_links(state, edge_id{12}, clockwise_number{13}, widdershins_number{15});
    expect_links(state, edge_id{15}, clockwise_number{12}, widdershins_number{14});
    expect_links(state, edge_id{13}, clockwise_number{14}, widdershins_number{12});
    expect_only_wavefront_changed(before, state);
}

// Node n's bisector is the n-th id given, whatever its number.
void check_first_rings_follow_bisector_at_node()
{
    solver_state state = make_unlinked_square_state();
    skeleton_solver::detail::link_initial_rings(state, make_edge_ids({6, 4, 7, 5}));
    expect_links(state, edge_id{6}, clockwise_number{4}, widdershins_number{5});
    expect_links(state, edge_id{4}, clockwise_number{7}, widdershins_number{6});
    expect_links(state, edge_id{7}, clockwise_number{5}, widdershins_number{4});
    expect_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{7});
}

// Two loops of two walls each: every bisector's two neighbours are the other one of its loop.
void check_rings_of_two()
{
    solver_state state = make_square_state_with_bisectors(0);
    state.graph.loops = {{.start = exterior_id{0}, .count = 2}, {.start = exterior_id{2}, .count = 2}};
    add_first_bisectors(state, {1, 0, 3, 2});
    skeleton_solver::detail::link_initial_rings(state, make_edge_ids({4, 5, 6, 7}));
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{5});
    expect_links(state, edge_id{5}, clockwise_number{4}, widdershins_number{4});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{7});
    expect_links(state, edge_id{7}, clockwise_number{6}, widdershins_number{6});
    skeleton_solver::detail::retire_bisectors(state, make_edge_ids({4, 5}));
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{7});
}

void check_retire_empties_both_slots()
{
    solver_state state = make_linked_square_state();
    solver_state const before = state;
    skeleton_solver::detail::retire_bisectors(state, make_edge_ids({4, 6}));
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{6}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{4});
    expect_links(state, edge_id{7}, clockwise_number{4}, widdershins_number{6});
    expect_only_wavefront_changed(before, state);
    skeleton_solver::detail::retire_bisectors(state, {});
    expect_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{4});
}

// A negative id names no slot, and the ids after it are still retired.
void check_retire_skips_a_negative_id()
{
    solver_state state = make_linked_square_state();
    solver_state const before = state;
    skeleton_solver::detail::retire_bisectors(state, make_edge_ids({-1, 4}));
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{4});
    expect_only_wavefront_changed(before, state);
}

void check_orbit(orbit_row const& row)
{
    auto const next = [&row](wavefront_member member) { return follow_orbit_step(row.steps, member); };
    std::vector<wavefront_member> const orbit = skeleton_solver::detail::find_orbit(next, make_member(row.start));
    std::vector<int> found;
    std::ranges::transform(orbit, std::back_inserter(found),
                           [](wavefront_member member) { return number_link(member); });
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
    solver_state const square = make_linked_square_state();
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(square, make_edge_ids({4}))), (rings_list{{4, 5, 6, 7}}));
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(square, make_edge_ids({6, 4}))),
              (rings_list{{6, 7, 4, 5}}));
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(square, make_edge_ids({4, 5, 6, 7}))),
              (rings_list{{4, 5, 6, 7}}));
    EXPECT_TRUE(skeleton_solver::detail::find_rings(square, {}).empty());
    solver_state const holed = make_linked_holed_state();
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(holed, make_edge_ids({8, 12}))),
              (rings_list{{8, 9, 10, 11}, {12, 13, 14, 15}}));
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(holed, make_edge_ids({13, 9}))),
              (rings_list{{13, 14, 15, 12}, {9, 10, 11, 8}}));
}

// Bisector 6 retired breaks the ring after 5: the ring from 4 runs to 6 and stops, and 7 starts a ring of its own.
void check_rings_among_leave_members_out()
{
    solver_state state = make_linked_square_state();
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings_among(state, make_edge_ids({4, 6}))),
              (rings_list{{4, 6}}));
    skeleton_solver::detail::retire_bisectors(state, make_edge_ids({6}));
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(state, make_edge_ids({4, 5, 7}))),
              (rings_list{{4, 5, 6}, {7}}));
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings_among(state, make_edge_ids({4, 5, 7}))),
              (rings_list{{4, 5}, {7}}));
}

void check_token_ends_ring()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{-2}, widdershins_number{7});
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(state, make_edge_ids({4, 5, 6, 7}))),
              (rings_list{{4}, {5, 6, 7}}));
}

// An id of -1 is upstream's absent link: the ring ends before it and never holds it.
void check_negative_link_ends_ring()
{
    solver_state state = make_linked_square_state();
    set_clockwise_edge(state, edge_id{4}, edge_id{-1});
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(state, make_edge_ids({4, 5, 6, 7}))),
              (rings_list{{4}, {5, 6, 7}}));
}

// An id past the slots joins the ring and ends it, since it has no stored link.
void check_link_past_the_slots_ends_ring()
{
    solver_state state = make_linked_square_state();
    set_clockwise_edge(state, edge_id{4}, edge_id{99});
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(state, make_edge_ids({4, 5, 6, 7}))),
              (rings_list{{4, 99}, {5, 6, 7}}));
    set_clockwise_edge(state, edge_id{4}, edge_id{8}); // the first id past the 8 slots
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings(state, make_edge_ids({4, 5, 6, 7}))),
              (rings_list{{4, 8}, {5, 6, 7}}));
}

void check_rings_among_skip_a_member_past_the_slots()
{
    solver_state state = make_linked_square_state();
    set_clockwise_edge(state, edge_id{4}, edge_id{99});
    EXPECT_EQ(list_rings(skeleton_solver::detail::find_rings_among(state, make_edge_ids({4, 5}))),
              (rings_list{{4}, {5}}));
}
}
