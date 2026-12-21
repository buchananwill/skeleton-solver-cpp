#include "exterior_graph.h"
#include "geometry_rows.h"
#include "same_bits.h"
#include "special_values.h"
#include "test_registry.h"

#include <skeleton_solver/geometry_measures.h>
#include <skeleton_solver/strip.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::strip_boundary;
using skeleton_solver::vector2;
using skeleton_solver::detail::ring_direction;
using ring_points = std::vector<vector2>;
using square_side = skeleton_solver::strong_value<struct square_side_tag, double>;

inline constexpr std::string_view measure_prefix = "skeleton.geometry.measures.";
inline constexpr double measure_far_origin = 1e12;

struct span_measure_row
{
    std::string_view name;
    ring_points ring;
    double expected;
};

struct strip_area_row
{
    std::string_view name;
    strip_boundary boundary;
    std::vector<ring_points> holes;
    double expected;
};

[[nodiscard]] ring_points make_measured_square(vector2 corner, square_side side, ring_direction direction);
[[nodiscard]] std::vector<span_measure_row> make_ring_area_rows();
[[nodiscard]] std::vector<strip_area_row> make_strip_area_rows();
[[nodiscard]] std::vector<span_measure_row> make_boundary_scale_rows();
template <auto Measure>
void add_span_measure_row(span_measure_row const& row);
void add_strip_area_row(strip_area_row const& row);

void add_measure_rows()
{
    for (auto const& row : make_ring_area_rows())
    {
        add_span_measure_row<skeleton_solver::compute_ring_area>(row);
    }
    for (auto const& row : make_strip_area_rows())
    {
        add_strip_area_row(row);
    }
    for (auto const& row : make_boundary_scale_rows())
    {
        add_span_measure_row<skeleton_solver::compute_boundary_scale>(row);
    }
}

ring_points make_measured_square(vector2 corner, square_side side, ring_direction direction)
{
    vector2 const up{.x = corner.x, .y = corner.y + side.value};
    vector2 const across{.x = corner.x + side.value, .y = corner.y + side.value};
    vector2 const right{.x = corner.x + side.value, .y = corner.y};
    if (direction == ring_direction::clockwise)
    {
        return {corner, up, across, right};
    }
    return {corner, right, across, up};
}

std::vector<span_measure_row> make_ring_area_rows()
{
    vector2 const origin{.x = 0, .y = 0};
    vector2 const far_corner{.x = measure_far_origin, .y = measure_far_origin};
    return {
        {.name = "ring_area.clockwise_square_negative",
         .ring = make_measured_square(origin, square_side{2}, ring_direction::clockwise),
         .expected = -4},
        {.name = "ring_area.counter_clockwise_square_positive",
         .ring = make_measured_square(origin, square_side{2}, ring_direction::widdershins),
         .expected = 4},
        {.name = "ring_area.clockwise_triangle_negative",
         .ring = {origin, {.x = 0, .y = 3}, {.x = 4, .y = 0}},
         .expected = -6},
        {.name = "ring_area.far_translation_keeps_area",
         .ring = make_measured_square(far_corner, square_side{3}, ring_direction::clockwise),
         .expected = -9},
        {.name = "ring_area.empty_ring_is_zero", .ring = {}, .expected = 0},
        {.name = "ring_area.single_point_is_zero", .ring = {{.x = 5, .y = 5}}, .expected = 0},
        {.name = "ring_area.collinear_ring_signed_zero",
         .ring = {origin, {.x = -1, .y = 0}, {.x = 2, .y = 0}},
         .expected = 0},
    };
}

std::vector<strip_area_row> make_strip_area_rows()
{
    vector2 const origin{.x = 0, .y = 0};
    vector2 const inside{.x = 1, .y = 1};
    vector2 const far_corner{.x = measure_far_origin, .y = measure_far_origin};
    vector2 const far_inside{.x = measure_far_origin + 1, .y = measure_far_origin + 1};
    return {
        {.name = "strip_area.clockwise_boundary_positive",
         .boundary = strip_boundary{make_measured_square(origin, square_side{4}, ring_direction::clockwise)},
         .holes = {},
         .expected = 16},
        {.name = "strip_area.counter_clockwise_boundary_positive",
         .boundary = strip_boundary{make_measured_square(origin, square_side{4}, ring_direction::widdershins)},
         .holes = {},
         .expected = 16},
        {.name = "strip_area.hole_subtracted",
         .boundary = strip_boundary{make_measured_square(origin, square_side{4}, ring_direction::clockwise)},
         .holes = {make_measured_square(inside, square_side{2}, ring_direction::widdershins)},
         .expected = 12},
        {.name = "strip_area.clockwise_hole_subtracted_too",
         .boundary = strip_boundary{make_measured_square(origin, square_side{4}, ring_direction::clockwise)},
         .holes = {make_measured_square(inside, square_side{2}, ring_direction::clockwise)},
         .expected = 12},
        {.name = "strip_area.two_holes_subtracted",
         .boundary = strip_boundary{make_measured_square(origin, square_side{4}, ring_direction::clockwise)},
         .holes = {make_measured_square(inside, square_side{2}, ring_direction::widdershins),
                   make_measured_square({.x = 3, .y = 3}, square_side{0.5}, ring_direction::widdershins)},
         .expected = 11.75},
        {.name = "strip_area.far_translation_keeps_area",
         .boundary = strip_boundary{make_measured_square(far_corner, square_side{3}, ring_direction::clockwise)},
         .holes = {make_measured_square(far_inside, square_side{1}, ring_direction::widdershins)},
         .expected = 8},
        {.name = "strip_area.empty_boundary_signed_zero", .boundary = strip_boundary{}, .holes = {}, .expected = 0},
        {.name = "strip_area.hole_as_large_as_boundary_signed_zero",
         .boundary = strip_boundary{make_measured_square(origin, square_side{4}, ring_direction::clockwise)},
         .holes = {make_measured_square(origin, square_side{4}, ring_direction::widdershins)},
         .expected = 0},
    };
}

std::vector<span_measure_row> make_boundary_scale_rows()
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
        {.name = "boundary_scale.empty_span_is_infinite", .ring = {}, .expected = infinity},
        {.name = "boundary_scale.not_a_number_point_nan",
         .ring = {{.x = 0, .y = 0}, {.x = quiet_nan, .y = 1}, {.x = 3, .y = 4}},
         .expected = 1},
    };
}

template <auto Measure>
void add_span_measure_row(span_measure_row const& row)
{
    add_test(std::string{measure_prefix} + std::string{row.name}, [row] {
        double const measured = Measure(row.ring).value;
        EXPECT_TRUE(have_same_bits("measured", "expected", measured, row.expected));
    });
}

void add_strip_area_row(strip_area_row const& row)
{
    add_test(std::string{measure_prefix} + std::string{row.name}, [row] {
        skeleton_solver::strip_area const measured =
            skeleton_solver::compute_strip_area(skeleton_solver::strip{.supporting_walls = {},
                                                                       .supporting_weights = {},
                                                                       .boundary = row.boundary,
                                                                       .holes = row.holes,
                                                                       .frontage = skeleton_solver::strip_frontage{}});
        EXPECT_TRUE(have_same_bits("area", "expected", measured.value, row.expected));
    });
}
}
