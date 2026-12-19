#include "geometry_rows.h"
#include "same_bits.h"
#include "test_registry.h"

#include <skeleton_solver/geometry_measures.h>
#include <skeleton_solver/strip.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::vector2;
using ring_points = std::vector<vector2>;

inline constexpr std::string_view measure_prefix = "skeleton.geometry.measures.";
inline constexpr double far_origin = 1e12;
inline constexpr double measure_not_a_number = std::numeric_limits<double>::quiet_NaN();

struct ring_row
{
    std::string_view name;
    ring_points ring;
    double expected;
};

struct strip_row
{
    std::string_view name;
    ring_points boundary;
    std::vector<ring_points> holes;
    double expected;
};

enum class square_winding { clockwise, counter_clockwise };

[[nodiscard]] ring_points make_square(vector2 corner, double side, square_winding direction);
[[nodiscard]] std::vector<ring_row> make_ring_rows();
[[nodiscard]] std::vector<strip_row> make_strip_rows();
[[nodiscard]] std::vector<ring_row> make_scale_rows();
void add_ring_row(ring_row const& row);
void add_strip_row(strip_row const& row);
void add_scale_row(ring_row const& row);

void add_measure_rows()
{
    for (auto const& row : make_ring_rows())
    {
        add_ring_row(row);
    }
    for (auto const& row : make_strip_rows())
    {
        add_strip_row(row);
    }
    for (auto const& row : make_scale_rows())
    {
        add_scale_row(row);
    }
}

ring_points make_square(vector2 corner, double side, square_winding direction)
{
    vector2 const up{.x = corner.x, .y = corner.y + side};
    vector2 const across{.x = corner.x + side, .y = corner.y + side};
    vector2 const right{.x = corner.x + side, .y = corner.y};
    if (direction == square_winding::clockwise)
    {
        return {corner, up, across, right};
    }
    return {corner, right, across, up};
}

std::vector<ring_row> make_ring_rows()
{
    vector2 const origin{.x = 0, .y = 0};
    vector2 const far_corner{.x = far_origin, .y = far_origin};
    return {
        {.name = "ring_area.clockwise_square_negative",
         .ring = make_square(origin, 2, square_winding::clockwise),
         .expected = -4},
        {.name = "ring_area.counter_clockwise_square_positive",
         .ring = make_square(origin, 2, square_winding::counter_clockwise),
         .expected = 4},
        {.name = "ring_area.clockwise_triangle_negative",
         .ring = {origin, {.x = 0, .y = 3}, {.x = 4, .y = 0}},
         .expected = -6},
        {.name = "ring_area.far_translation_keeps_area",
         .ring = make_square(far_corner, 3, square_winding::clockwise),
         .expected = -9},
        {.name = "ring_area.empty_ring_is_zero", .ring = {}, .expected = 0},
        {.name = "ring_area.single_point_is_zero", .ring = {{.x = 5, .y = 5}}, .expected = 0},
        {.name = "ring_area.collinear_ring_signed_zero",
         .ring = {origin, {.x = -1, .y = 0}, {.x = 2, .y = 0}},
         .expected = 0},
    };
}

std::vector<strip_row> make_strip_rows()
{
    vector2 const origin{.x = 0, .y = 0};
    vector2 const inside{.x = 1, .y = 1};
    vector2 const far_corner{.x = far_origin, .y = far_origin};
    vector2 const far_inside{.x = far_origin + 1, .y = far_origin + 1};
    return {
        {.name = "strip_area.clockwise_boundary_positive",
         .boundary = make_square(origin, 4, square_winding::clockwise),
         .holes = {},
         .expected = 16},
        {.name = "strip_area.counter_clockwise_boundary_positive",
         .boundary = make_square(origin, 4, square_winding::counter_clockwise),
         .holes = {},
         .expected = 16},
        {.name = "strip_area.hole_subtracted",
         .boundary = make_square(origin, 4, square_winding::clockwise),
         .holes = {make_square(inside, 2, square_winding::counter_clockwise)},
         .expected = 12},
        {.name = "strip_area.clockwise_hole_subtracted_too",
         .boundary = make_square(origin, 4, square_winding::clockwise),
         .holes = {make_square(inside, 2, square_winding::clockwise)},
         .expected = 12},
        {.name = "strip_area.two_holes_subtracted",
         .boundary = make_square(origin, 4, square_winding::clockwise),
         .holes = {make_square(inside, 2, square_winding::counter_clockwise),
                   make_square({.x = 3, .y = 3}, 0.5, square_winding::counter_clockwise)},
         .expected = 11.75},
        {.name = "strip_area.far_translation_keeps_area",
         .boundary = make_square(far_corner, 3, square_winding::clockwise),
         .holes = {make_square(far_inside, 1, square_winding::counter_clockwise)},
         .expected = 8},
        {.name = "strip_area.empty_boundary_signed_zero", .boundary = {}, .holes = {}, .expected = 0},
        {.name = "strip_area.hole_as_large_as_boundary_signed_zero",
         .boundary = make_square(origin, 4, square_winding::clockwise),
         .holes = {make_square(origin, 4, square_winding::counter_clockwise)},
         .expected = 0},
    };
}

std::vector<ring_row> make_scale_rows()
{
    return {
        {.name = "boundary_scale.bounding_diagonal",
         .ring = {{.x = 1, .y = 1}, {.x = 4, .y = 5}, {.x = 2, .y = 2}},
         .expected = 5},
        {.name = "boundary_scale.negative_coordinates", .ring = {{.x = -3, .y = -4}, {.x = 0, .y = 0}}, .expected = 5},
        {.name = "boundary_scale.horizontal_line",
         .ring = {{.x = 0, .y = 0}, {.x = 3, .y = 0}, {.x = 1, .y = 0}},
         .expected = 3},
        {.name = "boundary_scale.single_point_is_one", .ring = {{.x = 7, .y = 7}}, .expected = 1},
        {.name = "boundary_scale.coincident_points_are_one",
         .ring = {{.x = 2, .y = 2}, {.x = 2, .y = 2}},
         .expected = 1},
        {.name = "boundary_scale.empty_span_is_one", .ring = {}, .expected = 1},
        {.name = "boundary_scale.not_a_number_point_nan",
         .ring = {{.x = 0, .y = 0}, {.x = measure_not_a_number, .y = 1}, {.x = 3, .y = 4}},
         .expected = 1},
    };
}

void add_ring_row(ring_row const& row)
{
    add_test(std::string{measure_prefix} + std::string{row.name}, [row] {
        auto const measured = skeleton_solver::compute_ring_area(row.ring);
        EXPECT_TRUE(have_same_bits("area", "expected", measured.value, row.expected));
    });
}

void add_strip_row(strip_row const& row)
{
    add_test(std::string{measure_prefix} + std::string{row.name}, [row] {
        auto const measured = skeleton_solver::compute_strip_area(
            skeleton_solver::strip{.supporting_walls = {},
                                   .supporting_weights = {},
                                   .boundary = skeleton_solver::strip_boundary{row.boundary},
                                   .holes = row.holes,
                                   .frontage = skeleton_solver::strip_frontage{}});
        EXPECT_TRUE(have_same_bits("area", "expected", measured.value, row.expected));
    });
}

void add_scale_row(ring_row const& row)
{
    add_test(std::string{measure_prefix} + std::string{row.name}, [row] {
        auto const measured = skeleton_solver::compute_boundary_scale(row.ring);
        EXPECT_TRUE(have_same_bits("scale", "expected", measured.value, row.expected));
    });
}
}
