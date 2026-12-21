#include "collision_event.h"
#include "graph_edits.h"
#include "solve_stages_checks.h"
#include "solve_stages_colliding_pair.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wavefront_link_types.h"
#include "wavefront_links.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::collapse_sides;
using skeleton_solver::detail::colliding_edges;
using skeleton_solver::detail::linked_segment;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_segment;

struct guard_row
{
    std::string name;
    int from;
    int to;
    bool is_expected_refused;
};

void check_token_equals_no_id();
void check_token_breaks_segment();
void check_segments_ascend_with_link();
void check_guard(guard_row const& row);
void check_token_never_refuses();
void check_absent_link_equals_minus_one();
void check_face_closed();
void check_face_closed_without_bisectors();
void check_collapse_sides();
void check_neighbours();
void check_unstored_ids_have_no_links();

[[nodiscard]] colliding_edges make_colliding_edges(int instigator, int target);
[[nodiscard]] std::array<int, 2> list_sides(std::optional<collapse_sides> sides);
[[nodiscard]] std::vector<std::array<int, 2>> list_segments(solver_state const& state, int wall);

void add_link_query_rows()
{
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
    add_test("skeleton.solve_stages.links.guard.absent_link_equals_minus_one", check_absent_link_equals_minus_one);
    add_test("skeleton.solve_stages.links.face_closed", check_face_closed);
    add_test("skeleton.solve_stages.links.face_closed_without_bisectors", check_face_closed_without_bisectors);
    add_test("skeleton.solve_stages.links.collapse_sides", check_collapse_sides);
    add_test("skeleton.solve_stages.links.neighbours", check_neighbours);
    add_test("skeleton.solve_stages.links.unstored_ids_have_no_links", check_unstored_ids_have_no_links);
}

colliding_edges make_colliding_edges(int instigator, int target)
{
    return make_colliding_pair(skeleton_solver::detail::instigator_id{edge_id{instigator}},
                               skeleton_solver::detail::collision_target_id{edge_id{target}});
}

std::array<int, 2> list_sides(std::optional<collapse_sides> sides)
{
    if (!sides.has_value())
    {
        return {-1, -1};
    }
    return {sides->widdershins.value.value, sides->clockwise.value.value};
}

std::vector<std::array<int, 2>> list_segments(solver_state const& state, int wall)
{
    std::vector<linked_segment> const found = skeleton_solver::detail::find_linked_segments(state, exterior_id{wall});
    std::vector<std::array<int, 2>> listed;
    std::ranges::transform(found, std::back_inserter(listed), [](linked_segment const& segment) {
        return std::array<int, 2>{segment.from.value.value, number_link(segment.to.value)};
    });
    return listed;
}

// Token 0 is no edge 0, in a neighbour test, a collapse and the guard alike.
void check_token_equals_no_id()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{-2}, widdershins_number{7});
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(4, 0)));
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(4, 5)));
    EXPECT_FALSE(skeleton_solver::detail::find_collapse_sides(state, make_colliding_edges(4, 0)).has_value());
}

void check_token_breaks_segment()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{-3}, widdershins_number{7});
    std::vector<linked_segment> const segments = skeleton_solver::detail::find_linked_segments(state, exterior_id{0});
    ASSERT_EQ(segments.size(), 1U);
    EXPECT_EQ(segments[0].from.value.value, 4);
    EXPECT_EQ(number_link(segments[0].to.value), -3);
}

// Three bisectors share wall 0 and their links run 4 to 6, 5 to 4: the segments still come in ascending id.
void check_segments_ascend_with_link()
{
    using segment_list = std::vector<std::array<int, 2>>;
    solver_state state = make_square_state_with_bisectors(3);
    set_links(state, edge_id{4}, clockwise_number{6}, widdershins_number{-1});
    set_links(state, edge_id{5}, clockwise_number{4}, widdershins_number{-1});
    set_links(state, edge_id{6}, clockwise_number{-1}, widdershins_number{-1});
    EXPECT_EQ(list_segments(state, 0), (segment_list{{4, 6}, {5, 4}, {6, -1}}));
    EXPECT_TRUE(list_segments(state, 3).empty());
    skeleton_solver::detail::accept_edges(state, make_edge_ids({5}));
    EXPECT_EQ(list_segments(state, 0), (segment_list{{4, 6}, {6, -1}}));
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
    set_links(state, edge_id{4}, clockwise_number{-2}, widdershins_number{-2});
    wavefront_segment const segment{.wall = exterior_id{0},
                                    .from = skeleton_solver::detail::segment_from_id{edge_id{0}},
                                    .to = skeleton_solver::detail::segment_to_id{edge_id{0}}};
    EXPECT_FALSE(skeleton_solver::detail::is_refused_by_neighbours(
        state, skeleton_solver::detail::instigator_id{edge_id{4}}, segment));
}

// Upstream's absent link is -1, so an instigator with no links refuses a segment that names -1 at either end.
void check_absent_link_equals_minus_one()
{
    solver_state state = make_linked_square_state();
    set_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    wavefront_segment const from_none{.wall = exterior_id{0},
                                      .from = skeleton_solver::detail::segment_from_id{edge_id{-1}},
                                      .to = skeleton_solver::detail::segment_to_id{edge_id{6}}};
    wavefront_segment const to_none{.wall = exterior_id{0},
                                    .from = skeleton_solver::detail::segment_from_id{edge_id{6}},
                                    .to = skeleton_solver::detail::segment_to_id{edge_id{-1}}};
    skeleton_solver::detail::instigator_id const instigator{edge_id{4}};
    EXPECT_TRUE(skeleton_solver::detail::is_refused_by_neighbours(state, instigator, from_none));
    EXPECT_TRUE(skeleton_solver::detail::is_refused_by_neighbours(state, instigator, to_none));
}

// Wall 0 is named by 4 as clockwise parent and by 5 as widdershins parent, and so on round the square.
void check_face_closed()
{
    solver_state state = make_linked_square_state();
    for (int wall = 0; wall < 4; ++wall)
    {
        EXPECT_FALSE(skeleton_solver::detail::is_face_closed(state, exterior_id{wall})) << "wall " << wall;
    }
    skeleton_solver::detail::accept_edges(state, make_edge_ids({4, 5}));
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
    EXPECT_EQ(list_sides(skeleton_solver::detail::find_collapse_sides(state, make_colliding_edges(4, 5))),
              (sides_list{4, 5}));
    EXPECT_EQ(list_sides(skeleton_solver::detail::find_collapse_sides(state, make_colliding_edges(5, 4))),
              (sides_list{4, 5}));
    EXPECT_EQ(list_sides(skeleton_solver::detail::find_collapse_sides(state, make_colliding_edges(4, 6))),
              (sides_list{-1, -1}));
    // A ring of two: each is the other's clockwise neighbour, and the first of the two asked is the widdershins one.
    solver_state pair = make_linked_square_state();
    link_ring(pair, {4, 5});
    EXPECT_EQ(list_sides(skeleton_solver::detail::find_collapse_sides(pair, make_colliding_edges(4, 5))),
              (sides_list{4, 5}));
    EXPECT_EQ(list_sides(skeleton_solver::detail::find_collapse_sides(pair, make_colliding_edges(5, 4))),
              (sides_list{5, 4}));
}

void check_neighbours()
{
    solver_state const state = make_linked_square_state();
    EXPECT_TRUE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(4, 5)));
    EXPECT_TRUE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(5, 4)));
    EXPECT_TRUE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(4, 7)));
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(4, 6)));
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(6, 4)));
}

// An id past the slots and a negative id have no stored link, which upstream reads as -1: it equals an id of -1 and no
// other. The state has 8 slots.
void check_unstored_ids_have_no_links()
{
    using sides_list = std::array<int, 2>;
    solver_state const state = make_linked_square_state();
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(4, 8)));
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(8, 4)));
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(4, 99)));
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(99, 4)));
    EXPECT_FALSE(skeleton_solver::detail::are_neighbours(state, make_colliding_edges(-1, 5)));
    EXPECT_EQ(list_sides(skeleton_solver::detail::find_collapse_sides(state, make_colliding_edges(-1, 99))),
              (sides_list{99, -1}));
    EXPECT_EQ(list_sides(skeleton_solver::detail::find_collapse_sides(state, make_colliding_edges(8, -1))),
              (sides_list{8, -1}));
}
}
