#include "face_clipping.h"
#include "geometry_rows.h"
#include "interactive_demo_point_bits.h"
#include "same_bits.h"
#include "special_values.h"
#include "test_registry.h"
#include "tile_union.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The two crossings' bits are decision 30's arithmetic, worked in IEEE-754 doubles outside the library; every other
// expectation is exact.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::node_id;
using skeleton_solver::offset_time;
using skeleton_solver::vector2;
using skeleton_solver::detail::crossing_cache;
using skeleton_solver::detail::face_point;
using kept_ring = skeleton_solver::strong_value<struct kept_ring_tag, ring_points>;
using expected_contours = skeleton_solver::strong_value<struct expected_contours_tag, std::vector<ring_points>>;

inline constexpr std::string_view clip_prefix = "skeleton.geometry.stages.clip.";
inline constexpr std::string_view union_prefix = "skeleton.geometry.stages.union.";
// (0.7, 0.7) at time 3 from (0, 0) at time 0, at depth 1.
inline constexpr double crossing_from_origin = 0x1.dddddddddddddp-3;
// (0.1, 0.1) at time 0.1 to (0.7, 0.7) at time 3, at depth 1, from the lower node; from the higher it is 0x1...6bp-2.
inline constexpr double crossing_from_lower_node = 0x1.25136bb25136cp-2;
inline constexpr double inside_above_depth_one = 1.0000000005;
inline constexpr double negative_nan = std::bit_cast<double>(std::uint64_t{0xfff8000000000000});

struct clip_row
{
    std::string_view name;
    std::vector<face_point> face;
    offset_time depth;
    ring_points expected;
};

struct drop_row
{
    std::string_view name;
    ring_points ring;
    kept_ring expected;
};

struct tile_union_row
{
    std::string_view name;
    std::vector<ring_points> tiles;
    expected_contours expected;
};

[[nodiscard]] face_point make_face_point(node_id node, vector2 position, offset_time offset);
[[nodiscard]] std::vector<face_point> make_triangle_face(offset_time first, offset_time second, offset_time third);
[[nodiscard]] std::vector<face_point> make_lower_node_face();
[[nodiscard]] std::vector<clip_row> make_clip_rows();
[[nodiscard]] std::vector<drop_row> make_drop_rows();
[[nodiscard]] std::vector<tile_union_row> make_cancelling_union_rows();
[[nodiscard]] std::vector<tile_union_row> make_turning_union_rows();
[[nodiscard]] std::vector<tile_union_row> make_walk_limit_union_rows();
[[nodiscard]] std::vector<ring_points> make_pinched_triangles(std::span<vector2 const> corners);
void expect_same_ring(std::span<vector2 const> actual, std::span<vector2 const> expected);
void expect_same_contours(std::span<ring_points const> actual, std::span<ring_points const> expected);
void add_clip_row(clip_row const& row);
void add_drop_row(drop_row const& row);
void add_union_row(tile_union_row const& row);
void check_cached_crossing_reused_by_low_then_high_node();
void check_not_a_number_fraction_interpolates();

void add_clip_rows()
{
    for (auto const& row : make_clip_rows())
    {
        add_clip_row(row);
    }
    add_test(std::string{clip_prefix} + "crossing_cached_by_low_then_high_node",
             check_cached_crossing_reused_by_low_then_high_node);
    add_test(std::string{clip_prefix} + "not_a_number_fraction_interpolates_nan",
             check_not_a_number_fraction_interpolates);
    for (auto const& row : make_drop_rows())
    {
        add_drop_row(row);
    }
}

void add_union_rows()
{
    for (auto const& rows : {make_cancelling_union_rows(), make_turning_union_rows(), make_walk_limit_union_rows()})
    {
        for (auto const& row : rows)
        {
            add_union_row(row);
        }
    }
}

face_point make_face_point(node_id node, vector2 position, offset_time offset)
{
    return {.node = node, .position = position, .offset = offset};
}

std::vector<face_point> make_triangle_face(offset_time first, offset_time second, offset_time third)
{
    return {
        make_face_point(node_id{0}, {.x = 0, .y = 0}, first),
        make_face_point(node_id{1}, {.x = 2, .y = 0}, second),
        make_face_point(node_id{2}, {.x = 1, .y = 2}, third),
    };
}

// Its second arc runs from node 2, outside depth 1, to node 1, inside it.
std::vector<face_point> make_lower_node_face()
{
    return {
        make_face_point(node_id{0}, {.x = 0, .y = 0}, offset_time{0}),
        make_face_point(node_id{2}, {.x = 0.7, .y = 0.7}, offset_time{3}),
        make_face_point(node_id{1}, {.x = 0.1, .y = 0.1}, offset_time{0.1}),
    };
}

std::vector<clip_row> make_clip_rows()
{
    double const above_epsilon = std::nextafter(1e-9, 1.0);
    return {
        {.name = "at_depth_plus_epsilon_included",
         .face = make_triangle_face(offset_time{0}, offset_time{0}, offset_time{1e-9}),
         .depth = offset_time{0},
         .expected = {{.x = 0, .y = 0}, {.x = 2, .y = 0}, {.x = 1, .y = 2}}},
        {.name = "above_depth_plus_epsilon_excluded",
         .face = make_triangle_face(offset_time{0}, offset_time{0}, offset_time{above_epsilon}),
         .depth = offset_time{0},
         .expected = {{.x = 0, .y = 0}, {.x = 2, .y = 0}}},
        {.name = "all_inside_kept",
         .face = make_triangle_face(offset_time{0}, offset_time{0}, offset_time{2}),
         .depth = offset_time{2},
         .expected = {{.x = 0, .y = 0}, {.x = 2, .y = 0}, {.x = 1, .y = 2}}},
        {.name = "crossings_interpolate",
         .face = make_triangle_face(offset_time{0}, offset_time{0}, offset_time{2}),
         .depth = offset_time{1},
         .expected = {{.x = 0, .y = 0}, {.x = 2, .y = 0}, {.x = 1.5, .y = 1}, {.x = 0.5, .y = 1}}},
        {.name = "crossing_from_lower_node",
         .face = make_lower_node_face(),
         .depth = offset_time{1},
         .expected = {{.x = 0, .y = 0},
                      {.x = crossing_from_origin, .y = crossing_from_origin},
                      {.x = crossing_from_lower_node, .y = crossing_from_lower_node},
                      {.x = 0.1, .y = 0.1}}},
        {.name = "low_clamp_at_low_position",
         .face = make_triangle_face(offset_time{0}, offset_time{inside_above_depth_one}, offset_time{2}),
         .depth = offset_time{1},
         .expected = {{.x = 0, .y = 0}, {.x = 2, .y = 0}, {.x = 0.5, .y = 1}}},
        {.name = "high_clamp_at_high_position",
         .face = make_triangle_face(offset_time{0}, offset_time{5}, offset_time{inside_above_depth_one}),
         .depth = offset_time{1},
         .expected = {{.x = 0, .y = 0}, {.x = 0.4, .y = 0}, {.x = 1, .y = 2}}},
        {.name = "all_outside_empty",
         .face = make_triangle_face(offset_time{2}, offset_time{2}, offset_time{2}),
         .depth = offset_time{1},
         .expected = {}},
        {.name = "empty_face_empty", .face = {}, .depth = offset_time{1}, .expected = {}},
    };
}

std::vector<drop_row> make_drop_rows()
{
    return {
        {.name = "drop.repeats_dropped",
         .ring = {{.x = 0, .y = 0}, {.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 1, .y = 1}, {.x = 1, .y = 1}},
         .expected = kept_ring{{{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 1, .y = 1}}}},
        {.name = "drop.negative_zero_repeat_signed_zero",
         .ring = {{.x = 0, .y = 0}, {.x = -0.0, .y = 0}, {.x = 1, .y = 0}, {.x = 1, .y = -0.0}, {.x = 1, .y = 1}},
         .expected = kept_ring{{{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 1, .y = 1}}}},
        {.name = "drop.negative_zero_wrap_signed_zero",
         .ring = {{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 1, .y = 1}, {.x = -0.0, .y = -0.0}},
         .expected = kept_ring{{{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 1, .y = 1}}}},
        {.name = "drop.wrap_dropped",
         .ring = {{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 1, .y = 1}, {.x = 0, .y = 0}, {.x = 0, .y = 0}},
         .expected = kept_ring{{{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 1, .y = 1}}}},
        {.name = "drop.all_equal_keeps_one",
         .ring = {{.x = 2, .y = 3}, {.x = 2, .y = 3}, {.x = 2, .y = 3}},
         .expected = kept_ring{{{.x = 2, .y = 3}}}},
        {.name = "drop.empty", .ring = {}, .expected = kept_ring{}},
        {.name = "drop.not_a_number_never_equal_nan",
         .ring = {{.x = quiet_nan, .y = 0}, {.x = quiet_nan, .y = 0}, {.x = 1, .y = 1}},
         .expected = kept_ring{{{.x = quiet_nan, .y = 0}, {.x = quiet_nan, .y = 0}, {.x = 1, .y = 1}}}},
    };
}

std::vector<tile_union_row> make_cancelling_union_rows()
{
    vector2 const key_start{.x = 0, .y = 0};
    vector2 const key_end{.x = 0, .y = 1};
    vector2 const cancelled{.x = -1, .y = 0};
    vector2 const revived{.x = 1, .y = 0};
    return {
        {.name = "opposite_segments_cancel",
         .tiles = {{{.x = 0, .y = 0}, {.x = 0, .y = 1}, {.x = 1, .y = 1}, {.x = 1, .y = 0}},
                   {{.x = 1, .y = 0}, {.x = 1, .y = 1}, {.x = 2, .y = 1}, {.x = 2, .y = 0}}},
         .expected = expected_contours{{{{.x = 0, .y = 0},
                                         {.x = 0, .y = 1},
                                         {.x = 1, .y = 1},
                                         {.x = 2, .y = 1},
                                         {.x = 2, .y = 0},
                                         {.x = 1, .y = 0}}}}},
        // Were the revived segment moved to the end, the contour would open at (0, 1).
        {.name = "key_counted_to_zero_and_back_keeps_first_insertion",
         .tiles = {{key_start, key_end, cancelled}, {key_end, key_start, cancelled}, {key_start, key_end, revived}},
         .expected = expected_contours{{{key_start, key_end, revived}}}},
        {.name = "last_written_point_signed_zero",
         .tiles = {{{.x = 0, .y = 0}, {.x = 0, .y = 1}, {.x = 1, .y = 1}, {.x = -0.0, .y = 0}}},
         .expected = expected_contours{{{{.x = -0.0, .y = 0}, {.x = 0, .y = 1}, {.x = 1, .y = 1}}}}},
        {.name = "not_a_number_keys_one_nan",
         .tiles = {{{.x = quiet_nan, .y = 0}, {.x = 0, .y = 1}, {.x = 1, .y = 1}, {.x = negative_nan, .y = 0}}},
         .expected = expected_contours{{{{.x = negative_nan, .y = 0}, {.x = 0, .y = 1}, {.x = 1, .y = 1}}}}},
        {.name = "closed_three_vertices_kept",
         .tiles = {{{.x = 0, .y = 0}, {.x = 0, .y = 1}, {.x = 1, .y = 0}}},
         .expected = expected_contours{{{{.x = 0, .y = 0}, {.x = 0, .y = 1}, {.x = 1, .y = 0}}}}},
        {.name = "two_vertex_tile_cancels", .tiles = {{key_start, key_end}}, .expected = expected_contours{}},
        {.name = "no_tiles_no_contour", .tiles = {}, .expected = expected_contours{}},
    };
}

std::vector<tile_union_row> make_turning_union_rows()
{
    vector2 const pinch{.x = 0, .y = 0};
    vector2 const upper_left{.x = -1, .y = 1};
    vector2 const upper_right{.x = 1, .y = 1};
    vector2 const lower_right{.x = 1, .y = -1};
    vector2 const lower_left{.x = -1, .y = -1};
    vector2 const below{.x = 0, .y = -1};
    vector2 const further_below{.x = 0, .y = -2};
    vector2 const right{.x = 1, .y = 0};
    vector2 const further_right{.x = 2, .y = 0};
    vector2 const left{.x = -1, .y = 0};
    vector2 const further_left_below_zero{.x = -2, .y = -0.0};
    vector2 const above{.x = 0, .y = 1};
    vector2 const not_a_number_above{.x = quiet_nan, .y = 1};
    return {
        // The upper triangle is split at (0, 1), so the walk from there reaches the pinch while its sharpest target,
        // (-1, 1), comes second, after the lower triangle's.
        {.name = "pinch_takes_sharpest_clockwise_turn",
         .tiles = {{above, upper_right, pinch}, {lower_right, lower_left, pinch}, {upper_left, above, pinch}},
         .expected = expected_contours{{{above, upper_right, pinch, upper_left}, {lower_right, lower_left, pinch}}}},
        // The pinch's first target lies at a NaN angle, which never beats the finite turn after it.
        {.name = "not_a_number_turn_passed_over_nan",
         .tiles = {{left, pinch, not_a_number_above}, {pinch, upper_right, right}},
         .expected = expected_contours{{{left, pinch, upper_right, right, pinch, not_a_number_above}}}},
        // Both targets lie due right of the pinch, so their turns tie.
        {.name = "tied_turns_keep_first_target",
         .tiles = {{below, pinch, right}, {further_below, pinch, further_right}},
         .expected = expected_contours{{{below, pinch, right}, {pinch, further_right, further_below}}}},
        // Arriving from due left at +0 and leaving due left at -0, the turn is -2 pi, raised twice to the largest.
        {.name = "turn_raised_twice_signed_zero",
         .tiles = {{left, pinch, further_left_below_zero}, {upper_right, pinch, above}},
         .expected = expected_contours{{{left, pinch, above, upper_right, pinch, further_left_below_zero}}}},
    };
}

// Triangles about the origin, each (its second corner, the origin, its first), so a walk from the first arrives at the
// origin and turns into the next triangle; the points plus two let a walk through three triangles close, and no more.
std::vector<tile_union_row> make_walk_limit_union_rows()
{
    vector2 const origin{.x = 0, .y = 0};
    std::vector<vector2> const three_corners{{.x = 10, .y = 0}, {.x = 9, .y = 5},   {.x = -5, .y = 9},
                                             {.x = -9, .y = 5}, {.x = -5, .y = -9}, {.x = 0, .y = -10}};
    std::vector<vector2> const four_corners{{.x = 10, .y = 0},  {.x = 9, .y = 5},   {.x = 0, .y = 10},
                                            {.x = -5, .y = 9},  {.x = -10, .y = 0}, {.x = -9, .y = -5},
                                            {.x = 0, .y = -10}, {.x = 5, .y = -9}};
    std::vector<vector2> const six_corners{{.x = 10, .y = 0},   {.x = 9, .y = 4},   {.x = 5, .y = 9},
                                           {.x = 1, .y = 10},   {.x = -5, .y = 9},  {.x = -8, .y = 6},
                                           {.x = -10, .y = 0},  {.x = -9, .y = -4}, {.x = -5, .y = -9},
                                           {.x = -1, .y = -10}, {.x = 5, .y = -9},  {.x = 9, .y = -5}};
    return {
        {.name = "walk_closing_at_limit_kept",
         .tiles = make_pinched_triangles(three_corners),
         .expected = expected_contours{{{three_corners[1], origin, three_corners[2], three_corners[3], origin,
                                         three_corners[4], three_corners[5], origin, three_corners[0]}}}},
        {.name = "walk_passing_limit_dropped",
         .tiles = make_pinched_triangles(four_corners),
         .expected = expected_contours{}},
        // The first walk passes the limit at the origin, and the second, from the origin, stops at (9, 4) with three
        // vertices.
        {.name = "stopped_walk_dropped", .tiles = make_pinched_triangles(six_corners), .expected = expected_contours{}},
    };
}

// `corners` holds each triangle's first then second corner.
std::vector<ring_points> make_pinched_triangles(std::span<vector2 const> corners)
{
    vector2 const origin{.x = 0, .y = 0};
    std::vector<ring_points> tiles;
    for (std::size_t first = 0; first + 1 < corners.size(); first += 2)
    {
        tiles.push_back({corners[first + 1], origin, corners[first]});
    }
    return tiles;
}

void expect_same_ring(std::span<vector2 const> actual, std::span<vector2 const> expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < actual.size(); ++index)
    {
        SCOPED_TRACE(index);
        check_same_point(actual[index], expected[index]);
    }
}

void expect_same_contours(std::span<ring_points const> actual, std::span<ring_points const> expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < actual.size(); ++index)
    {
        SCOPED_TRACE(index);
        expect_same_ring(actual[index], expected[index]);
    }
}

void add_clip_row(clip_row const& row)
{
    add_test(std::string{clip_prefix} + std::string{row.name}, [row] {
        crossing_cache crossings{.depth = row.depth, .by_arc = {}};
        expect_same_ring(skeleton_solver::detail::clip_face(row.face, crossings), row.expected);
    });
}

void add_drop_row(drop_row const& row)
{
    add_test(std::string{clip_prefix} + std::string{row.name}, [row] {
        expect_same_ring(skeleton_solver::detail::drop_repeated_vertices(row.ring), row.expected.value);
    });
}

void add_union_row(tile_union_row const& row)
{
    add_test(std::string{union_prefix} + std::string{row.name},
             [row] { expect_same_contours(skeleton_solver::detail::unite_tiles(row.tiles), row.expected.value); });
}

// A crossing already held for (1, 2) is the one a walk from node 2 to node 1 is handed.
void check_cached_crossing_reused_by_low_then_high_node()
{
    vector2 const held{.x = 5, .y = 5};
    crossing_cache crossings{.depth = offset_time{1}, .by_arc = {{{1, 2}, held}}};
    std::vector<face_point> const face = make_lower_node_face();
    expect_same_ring(
        skeleton_solver::detail::clip_face(face, crossings),
        ring_points{
            {.x = 0, .y = 0}, {.x = crossing_from_origin, .y = crossing_from_origin}, held, {.x = 0.1, .y = 0.1}});
    ASSERT_EQ(crossings.by_arc.size(), std::size_t{2});
    check_same_point(crossings.by_arc.at({0, 2}), {.x = crossing_from_origin, .y = crossing_from_origin});
    check_same_point(crossings.by_arc.at({1, 2}), held);
}

// A NaN time makes a NaN fraction, which neither clamp takes.
void check_not_a_number_fraction_interpolates()
{
    std::vector<face_point> const face = make_triangle_face(offset_time{0}, offset_time{0}, offset_time{quiet_nan});
    crossing_cache crossings{.depth = offset_time{1}, .by_arc = {}};
    std::vector<vector2> const clipped = skeleton_solver::detail::clip_face(face, crossings);
    ASSERT_EQ(clipped.size(), std::size_t{4});
    check_same_point(clipped[0], {.x = 0, .y = 0});
    check_same_point(clipped[1], {.x = 2, .y = 0});
    for (std::size_t index = 2; index < clipped.size(); ++index)
    {
        SCOPED_TRACE(index);
        EXPECT_TRUE(have_same_number("x", "NaN", clipped[index].x, quiet_nan));
        EXPECT_TRUE(have_same_number("y", "NaN", clipped[index].y, quiet_nan));
    }
}
}
