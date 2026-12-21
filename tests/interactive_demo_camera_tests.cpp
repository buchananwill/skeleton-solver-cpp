#include "interactive_demo_camera_rows.h"
#include "interactive_demo_point_bits.h"
#include "interactive_demo_rows.h"
#include "same_bits.h"
#include "test_registry.h"

#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/solve_input.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::vector2;
using skeleton_solver_demo::camera;
using skeleton_solver_demo::canvas_height;
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::canvas_view;
using skeleton_solver_demo::canvas_width;
using skeleton_solver_demo::opening_kind;
using skeleton_solver_demo::points_per_length;
using skeleton_solver_demo::wheel_notches;

[[nodiscard]] std::optional<camera> make_camera(camera_row const& row);
[[nodiscard]] canvas_view make_wheel_view(wheel_row const& row);
void check_camera(camera_row const& row);
void check_wheel(wheel_row const& row);
void check_wheel_keeps_the_pointer_still();
void check_unit_size_worked_example();

void add_camera_rows()
{
    for (camera_row const& row : make_camera_rows())
    {
        add_test("skeleton.interactive_demo.mapping.camera_" + row.name, [row] { check_camera(row); });
    }
    for (wheel_row const& row : make_wheel_rows())
    {
        add_test("skeleton.interactive_demo.mapping.wheel_" + row.name, [row] { check_wheel(row); });
    }
    add_test("skeleton.interactive_demo.mapping.wheel_keeps_the_pointer_still", check_wheel_keeps_the_pointer_still);
    add_test("skeleton.interactive_demo.mapping.camera_unit_size_worked_example", check_unit_size_worked_example);
}

std::optional<camera> make_camera(camera_row const& row)
{
    switch (row.call)
    {
    case camera_call::opening_of_starting_input:
        return skeleton_solver_demo::make_opening_camera(row.input, row.size, opening_kind::starting_input);
    case camera_call::opening_of_opened_case:
        return skeleton_solver_demo::make_opening_camera(row.input, row.size, opening_kind::opened_case);
    case camera_call::unit:
        return skeleton_solver_demo::make_unit_camera(row.input);
    case camera_call::fit:
        return skeleton_solver_demo::fit_camera(row.input, row.size);
    }
    ADD_FAILURE() << "a camera call that the row table does not name";
    return std::nullopt;
}

void check_camera(camera_row const& row)
{
    std::optional<camera> const made = make_camera(row);
    if (!row.expected)
    {
        EXPECT_FALSE(made.has_value());
        return;
    }
    ASSERT_TRUE(made.has_value());
    camera const& actual = *made;
    camera const& expected = *row.expected;
    EXPECT_NEAR(actual.scale.value, expected.scale.value, decimal_scale_tolerance);
    check_same_point(actual.centre, expected.centre);
}

canvas_view make_wheel_view(wheel_row const& row)
{
    return {.size = make_size(canvas_width{880}, canvas_height{880}),
            .camera = {.scale = row.scale, .centre = {.x = 400, .y = 400}}};
}

void check_wheel(wheel_row const& row)
{
    canvas_view const view = make_wheel_view(row);
    std::optional<camera> const turned =
        skeleton_solver_demo::zoom_by_wheel(row.input, view, {.x = 500, .y = 100}, row.turned);
    if (row.result == wheel_result::refused)
    {
        EXPECT_FALSE(turned.has_value());
        return;
    }
    ASSERT_TRUE(turned.has_value());
    camera const& zoomed = *turned;
    EXPECT_NEAR(zoomed.scale.value, row.expected, row.tolerance);
    if (row.result == wheel_result::unmoved)
    {
        EXPECT_TRUE(have_same_bits("scale", "scale given", zoomed.scale.value, row.scale.value));
        check_same_point(zoomed.centre, view.camera.centre);
    }
}

void check_wheel_keeps_the_pointer_still()
{
    canvas_view const view{.size = make_size(canvas_width{880}, canvas_height{880}),
                           .camera = {.scale = points_per_length{2}, .centre = {.x = 400, .y = 400}}};
    canvas_point const pointer{.x = 500, .y = 100};
    std::optional<vector2> const under = skeleton_solver_demo::map_to_caller(view, pointer);
    ASSERT_TRUE(under.has_value());
    std::optional<camera> const turned = skeleton_solver_demo::zoom_by_wheel(
        skeleton_solver_demo::make_starting_input(), view, pointer, wheel_notches{3});
    ASSERT_TRUE(turned.has_value());
    std::optional<canvas_point> const still =
        skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = *turned}, *under);
    ASSERT_TRUE(still.has_value());
    canvas_point const& returned = *still;
    EXPECT_NEAR(returned.x, pointer.x, pointer_return_tolerance);
    EXPECT_NEAR(returned.y, pointer.y, pointer_return_tolerance);
}

// Canvas 3: the L on 880 by 880 has centre (400, 400), so (0, 0) is drawn at (40, 840).
void check_unit_size_worked_example()
{
    canvas_view const view{.size = make_size(canvas_width{880}, canvas_height{880}),
                           .camera =
                               skeleton_solver_demo::make_unit_camera(skeleton_solver_demo::make_starting_input())};
    std::optional<canvas_point> const origin = skeleton_solver_demo::map_to_canvas(view, {.x = 0, .y = 0});
    ASSERT_TRUE(origin.has_value());
    check_same_point(*origin, {.x = 40, .y = 840});
}
}
