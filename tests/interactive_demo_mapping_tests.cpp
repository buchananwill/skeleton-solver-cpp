#include "interactive_demo_point_bits.h"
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

// 800 by 600, centred on (0, 0), at this scale.
[[nodiscard]] canvas_view make_view_at_scale(points_per_length scale);
// The figures of the spec's worked examples: 100 points to a unit.
[[nodiscard]] canvas_view make_worked_view();
// The same canvas at a power of two, off the origin, so that every mapping below is exact in doubles.
[[nodiscard]] canvas_view make_dyadic_view();
void check_worked_mapping();
void check_worked_inverse();
void check_inverse_by_bits();
void check_worked_zoom();
void check_zoom_keeps_the_pointer_still();
void check_pan_follows_the_pointer();
void check_non_finite_points();
void check_unmappable_results();
void check_unusable_cameras_are_refused();
void check_unusable_pan_and_zoom_results();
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
    add_test("skeleton.interactive_demo.mapping.unusable_cameras_are_refused", check_unusable_cameras_are_refused);
    add_test("skeleton.interactive_demo.mapping.unusable_pan_and_zoom_results", check_unusable_pan_and_zoom_results);
    add_test("skeleton.interactive_demo.mapping.far_from_the_origin", check_far_from_the_origin);
}

canvas_view make_view_at_scale(points_per_length scale)
{
    return {.size = {.width = canvas_width{800}, .height = canvas_height{600}},
            .camera = {.scale = scale, .centre = {.x = 0, .y = 0}}};
}

canvas_view make_worked_view()
{
    return make_view_at_scale(points_per_length{100});
}

canvas_view make_dyadic_view()
{
    return {.size = {.width = canvas_width{800}, .height = canvas_height{600}},
            .camera = {.scale = points_per_length{64}, .centre = {.x = 0.25, .y = -0.75}}};
}

// Demo 45: y flips, with one scale.
void check_worked_mapping()
{
    std::optional<canvas_point> const mapped =
        skeleton_solver_demo::map_to_canvas(make_worked_view(), {.x = 1, .y = 2});
    ASSERT_TRUE(mapped.has_value());
    check_same_point(*mapped, {.x = 500, .y = 100});
}

void check_worked_inverse()
{
    std::optional<vector2> const mapped = skeleton_solver_demo::map_to_caller(make_worked_view(), {.x = 500, .y = 100});
    ASSERT_TRUE(mapped.has_value());
    check_same_point(*mapped, {.x = 1, .y = 2});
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
        check_same_point(*back, point);
    }
}

// Demo 46: that view zoomed by 2 about (500, 100) has scale 200 and centre (0.5, 1).
void check_worked_zoom()
{
    canvas_view const view = make_worked_view();
    canvas_point const pointer{.x = 500, .y = 100};
    std::optional<camera> const zoomed = skeleton_solver_demo::zoom_camera(view, pointer, zoom_factor{2});
    ASSERT_TRUE(zoomed.has_value());
    camera const& doubled_camera = *zoomed;
    EXPECT_TRUE(have_same_bits("scale", "expected scale", doubled_camera.scale.value, 200));
    check_same_point(doubled_camera.centre, {.x = 0.5, .y = 1});
    std::optional<canvas_point> const caller_point_on_canvas =
        skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = *zoomed}, {.x = 1, .y = 2});
    ASSERT_TRUE(caller_point_on_canvas.has_value());
    check_same_point(*caller_point_on_canvas, pointer);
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
            std::optional<camera> const zoomed = skeleton_solver_demo::zoom_camera(view, pointer, zoom_factor{factor});
            ASSERT_TRUE(zoomed.has_value());
            camera const& zoomed_camera = *zoomed;
            EXPECT_TRUE(have_same_bits("scale", "expected scale", zoomed_camera.scale.value, 64 * factor));
            std::optional<canvas_point> const still =
                skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = *zoomed}, *under);
            ASSERT_TRUE(still.has_value());
            check_same_point(*still, pointer);
        }
    }
}

void check_pan_follows_the_pointer()
{
    canvas_view const view = make_dyadic_view();
    canvas_point const moved{.x = 64, .y = -32};
    std::optional<camera> const panned = skeleton_solver_demo::pan_camera(view, canvas_offset{moved});
    ASSERT_TRUE(panned.has_value());
    camera const& panned_camera = *panned;
    EXPECT_TRUE(have_same_bits("scale", "expected scale", panned_camera.scale.value, 64));
    vector2 const point{.x = 1.5, .y = 2.25};
    std::optional<canvas_point> const before = skeleton_solver_demo::map_to_canvas(view, point);
    std::optional<canvas_point> const after =
        skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = *panned}, point);
    ASSERT_TRUE(before.has_value());
    ASSERT_TRUE(after.has_value());
    canvas_point const& was = *before;
    check_same_point(*after, {.x = was.x + moved.x, .y = was.y + moved.y});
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
    canvas_view const overflowing = make_view_at_scale(points_per_length{1e10});
    EXPECT_FALSE(skeleton_solver_demo::map_to_canvas(overflowing, {.x = 1.7e308, .y = 0}).has_value());
    canvas_view const flat = make_view_at_scale(points_per_length{0});
    EXPECT_FALSE(skeleton_solver_demo::map_to_caller(flat, {.x = 500, .y = 100}).has_value());
}

// Scale 0, below it, not a number and infinite, and a centre that is not finite, all give no mapping and no motion.
void check_unusable_cameras_are_refused()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    canvas_offset const nudge{canvas_point{.x = 10, .y = 10}};
    std::array<canvas_view, 6> views{
        {make_view_at_scale(points_per_length{0}),
         make_view_at_scale(points_per_length{-1}),
         make_view_at_scale(points_per_length{not_a_number}),
         make_view_at_scale(points_per_length{infinity}),
         {.size = make_worked_view().size,
          .camera = {.scale = points_per_length{100}, .centre = {.x = not_a_number, .y = 0}}},
         {.size = make_worked_view().size,
          .camera = {.scale = points_per_length{100}, .centre = {.x = 0, .y = infinity}}}}};
    for (auto const& view : views)
    {
        EXPECT_FALSE(skeleton_solver_demo::map_to_canvas(view, {.x = 1, .y = 2}).has_value());
        EXPECT_FALSE(skeleton_solver_demo::map_to_caller(view, {.x = 500, .y = 100}).has_value());
        EXPECT_FALSE(skeleton_solver_demo::pan_camera(view, nudge).has_value());
        EXPECT_FALSE(skeleton_solver_demo::zoom_camera(view, {.x = 500, .y = 100}, zoom_factor{2}).has_value());
    }
}

// A pan far beyond the range, and a zoom to a scale of 0, not a number or infinity, leave no camera.
void check_unusable_pan_and_zoom_results()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    canvas_view const tiny = make_view_at_scale(points_per_length{1e-300});
    canvas_offset const beyond_range{canvas_point{.x = 1e10, .y = 0}};
    canvas_offset const unnumbered{canvas_point{.x = not_a_number, .y = 0}};
    EXPECT_FALSE(skeleton_solver_demo::pan_camera(tiny, beyond_range).has_value());
    EXPECT_FALSE(skeleton_solver_demo::pan_camera(make_worked_view(), unnumbered).has_value());
    canvas_point const pointer{.x = 500, .y = 100};
    for (double const factor : {0.0, -2.0, not_a_number, infinity})
    {
        EXPECT_FALSE(skeleton_solver_demo::zoom_camera(make_worked_view(), pointer, zoom_factor{factor}).has_value());
    }
    EXPECT_FALSE(
        skeleton_solver_demo::zoom_camera(make_worked_view(), {.x = infinity, .y = 0}, zoom_factor{2}).has_value());
}

// 1e13 is exact in a double and so is its neighbour's difference, so the mapping through it is exact.
void check_far_from_the_origin()
{
    canvas_view const view{.size = {.width = canvas_width{800}, .height = canvas_height{600}},
                           .camera = {.scale = points_per_length{2}, .centre = {.x = 1e13, .y = 1e13}}};
    std::optional<canvas_point> const mapped =
        skeleton_solver_demo::map_to_canvas(view, {.x = 1e13 + 1, .y = 1e13 - 1});
    ASSERT_TRUE(mapped.has_value());
    check_same_point(*mapped, {.x = 402, .y = 302});
    std::optional<vector2> const back = skeleton_solver_demo::map_to_caller(view, *mapped);
    ASSERT_TRUE(back.has_value());
    check_same_point(*back, {.x = 1e13 + 1, .y = 1e13 - 1});
    std::optional<canvas_point> const far_from_the_centre =
        skeleton_solver_demo::map_to_canvas(make_worked_view(), {.x = 1e13, .y = 1e13});
    ASSERT_TRUE(far_from_the_centre.has_value());
    check_same_point(*far_from_the_centre, {.x = 400 + 1e15, .y = 300 - 1e15});
}
}
