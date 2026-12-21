#include "interactive_demo_rows.h"
#include "same_bits.h"
#include "test_registry.h"

#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::vector2;
using skeleton_solver_demo::camera;
using skeleton_solver_demo::canvas_height;
using skeleton_solver_demo::canvas_offset;
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::canvas_view;
using skeleton_solver_demo::canvas_width;
using skeleton_solver_demo::points_per_length;
using skeleton_solver_demo::zoom_factor;

// The figures of the spec's worked examples: 800 by 600, centred on (0, 0), at 100 points to a unit.
[[nodiscard]] canvas_view make_worked_view();
// The same canvas at a power of two, off the origin, so that every mapping below is exact in doubles.
[[nodiscard]] canvas_view make_dyadic_view();
void check_same_canvas_point(canvas_point actual, canvas_point expected);
void check_same_caller_point(vector2 actual, vector2 expected);
void check_worked_mapping();
void check_worked_inverse();
void check_inverse_by_bits();
void check_worked_zoom();
void check_zoom_keeps_the_pointer_still();
void check_pan_follows_the_pointer();
void check_non_finite_points();
void check_unmappable_results();
void check_far_from_the_origin();

void add_mapping_rows()
{
    add_test("skeleton.interactive_demo.mapping.worked_example", check_worked_mapping);
    add_test("skeleton.interactive_demo.mapping.worked_example_inverse", check_worked_inverse);
    add_test("skeleton.interactive_demo.mapping.inverse_by_bits", check_inverse_by_bits);
    add_test("skeleton.interactive_demo.mapping.worked_zoom", check_worked_zoom);
    add_test("skeleton.interactive_demo.mapping.zoom_keeps_the_pointer_still", check_zoom_keeps_the_pointer_still);
    add_test("skeleton.interactive_demo.mapping.pan_follows_the_pointer", check_pan_follows_the_pointer);
    add_test("skeleton.interactive_demo.mapping.non_finite_points", check_non_finite_points);
    add_test("skeleton.interactive_demo.mapping.unmappable_results", check_unmappable_results);
    add_test("skeleton.interactive_demo.mapping.far_from_the_origin", check_far_from_the_origin);
    add_camera_rows();
}

canvas_view make_worked_view()
{
    return {.size = {.width = canvas_width{800}, .height = canvas_height{600}},
            .camera = {.scale = points_per_length{100}, .centre = {.x = 0, .y = 0}}};
}

canvas_view make_dyadic_view()
{
    return {.size = {.width = canvas_width{800}, .height = canvas_height{600}},
            .camera = {.scale = points_per_length{64}, .centre = {.x = 0.25, .y = -0.75}}};
}

void check_same_canvas_point(canvas_point actual, canvas_point expected)
{
    EXPECT_TRUE(have_same_bits("x", "expected x", actual.x, expected.x));
    EXPECT_TRUE(have_same_bits("y", "expected y", actual.y, expected.y));
}

void check_same_caller_point(vector2 actual, vector2 expected)
{
    EXPECT_TRUE(have_same_bits("x", "expected x", actual.x, expected.x));
    EXPECT_TRUE(have_same_bits("y", "expected y", actual.y, expected.y));
}

// Demo 45: y flips, with one scale.
void check_worked_mapping()
{
    std::optional<canvas_point> const mapped =
        skeleton_solver_demo::map_to_canvas(make_worked_view(), {.x = 1, .y = 2});
    ASSERT_TRUE(mapped.has_value());
    check_same_canvas_point(*mapped, {.x = 500, .y = 100});
}

void check_worked_inverse()
{
    std::optional<vector2> const mapped = skeleton_solver_demo::map_to_caller(make_worked_view(), {.x = 500, .y = 100});
    ASSERT_TRUE(mapped.has_value());
    check_same_caller_point(*mapped, {.x = 1, .y = 2});
}

void check_inverse_by_bits()
{
    std::array<vector2, 4> const points{
        {{.x = 0, .y = 0}, {.x = 1, .y = 2}, {.x = -3.5, .y = 0.25}, {.x = 1000.125, .y = -77.75}}};
    for (auto const& point : points)
    {
        std::optional<canvas_point> const mapped = skeleton_solver_demo::map_to_canvas(make_dyadic_view(), point);
        ASSERT_TRUE(mapped.has_value());
        std::optional<vector2> const back = skeleton_solver_demo::map_to_caller(make_dyadic_view(), *mapped);
        ASSERT_TRUE(back.has_value());
        check_same_caller_point(*back, point);
    }
}

// Demo 46: that view zoomed by 2 about (500, 100) has scale 200 and centre (0.5, 1).
void check_worked_zoom()
{
    canvas_view const view = make_worked_view();
    canvas_point const pointer{.x = 500, .y = 100};
    camera const zoomed = skeleton_solver_demo::zoom_camera(view, pointer, zoom_factor{2});
    EXPECT_TRUE(have_same_bits("scale", "expected scale", zoomed.scale.value, 200));
    check_same_caller_point(zoomed.centre, {.x = 0.5, .y = 1});
    std::optional<canvas_point> const still =
        skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = zoomed}, {.x = 1, .y = 2});
    ASSERT_TRUE(still.has_value());
    check_same_canvas_point(*still, pointer);
}

void check_zoom_keeps_the_pointer_still()
{
    canvas_view const view = make_dyadic_view();
    std::array<canvas_point, 3> const pointers{{{.x = 0, .y = 0}, {.x = 800, .y = 600}, {.x = 123.5, .y = 456.25}}};
    for (auto const& pointer : pointers)
    {
        std::optional<vector2> const under = skeleton_solver_demo::map_to_caller(view, pointer);
        ASSERT_TRUE(under.has_value());
        for (double const factor : {2.0, 0.5, 4.0})
        {
            camera const zoomed = skeleton_solver_demo::zoom_camera(view, pointer, zoom_factor{factor});
            EXPECT_TRUE(have_same_bits("scale", "expected scale", zoomed.scale.value, 64 * factor));
            std::optional<canvas_point> const still =
                skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = zoomed}, *under);
            ASSERT_TRUE(still.has_value());
            check_same_canvas_point(*still, pointer);
        }
    }
}

void check_pan_follows_the_pointer()
{
    canvas_view const view = make_dyadic_view();
    canvas_point const moved{.x = 64, .y = -32};
    camera const panned = skeleton_solver_demo::pan_camera(view, canvas_offset{moved});
    EXPECT_TRUE(have_same_bits("scale", "expected scale", panned.scale.value, 64));
    vector2 const point{.x = 1.5, .y = 2.25};
    std::optional<canvas_point> const before = skeleton_solver_demo::map_to_canvas(view, point);
    std::optional<canvas_point> const after =
        skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = panned}, point);
    ASSERT_TRUE(before.has_value());
    ASSERT_TRUE(after.has_value());
    check_same_canvas_point(*after, {.x = (*before).x + moved.x, .y = (*before).y + moved.y});
}

void check_non_finite_points()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    std::array<vector2, 4> const points{
        {{.x = not_a_number, .y = 0}, {.x = 0, .y = not_a_number}, {.x = infinity, .y = 0}, {.x = 0, .y = -infinity}}};
    for (auto const& point : points)
    {
        EXPECT_FALSE(skeleton_solver_demo::map_to_canvas(make_worked_view(), point).has_value());
    }
    std::array<canvas_point, 2> const canvas_points{{{.x = not_a_number, .y = 0}, {.x = 0, .y = infinity}}};
    for (auto const& point : canvas_points)
    {
        EXPECT_FALSE(skeleton_solver_demo::map_to_caller(make_worked_view(), point).has_value());
    }
}

void check_unmappable_results()
{
    canvas_view overflowing = make_worked_view();
    overflowing.camera.scale = points_per_length{1e10};
    EXPECT_FALSE(skeleton_solver_demo::map_to_canvas(overflowing, {.x = 1.7e308, .y = 0}).has_value());
    canvas_view flat = make_worked_view();
    flat.camera.scale = points_per_length{0};
    EXPECT_FALSE(skeleton_solver_demo::map_to_caller(flat, {.x = 500, .y = 100}).has_value());
}

// 1e13 is exact in a double and so is its neighbour's difference, so the mapping through it is exact.
void check_far_from_the_origin()
{
    canvas_view const view{.size = {.width = canvas_width{800}, .height = canvas_height{600}},
                           .camera = {.scale = points_per_length{2}, .centre = {.x = 1e13, .y = 1e13}}};
    std::optional<canvas_point> const mapped =
        skeleton_solver_demo::map_to_canvas(view, {.x = 1e13 + 1, .y = 1e13 - 1});
    ASSERT_TRUE(mapped.has_value());
    check_same_canvas_point(*mapped, {.x = 402, .y = 302});
    std::optional<vector2> const back = skeleton_solver_demo::map_to_caller(view, *mapped);
    ASSERT_TRUE(back.has_value());
    check_same_caller_point(*back, {.x = 1e13 + 1, .y = 1e13 - 1});
    std::optional<canvas_point> const far_from_the_centre =
        skeleton_solver_demo::map_to_canvas(make_worked_view(), {.x = 1e13, .y = 1e13});
    ASSERT_TRUE(far_from_the_centre.has_value());
    check_same_canvas_point(*far_from_the_centre, {.x = 400 + 1e15, .y = 300 - 1e15});
}
}
