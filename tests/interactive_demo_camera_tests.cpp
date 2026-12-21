#include "interactive_demo_rows.h"
#include "same_bits.h"
#include "test_registry.h"

#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::vector2;
using skeleton_solver_demo::camera;
using skeleton_solver_demo::canvas_height;
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::canvas_size;
using skeleton_solver_demo::canvas_view;
using skeleton_solver_demo::canvas_width;
using skeleton_solver_demo::opening_kind;
using skeleton_solver_demo::points_per_length;
using skeleton_solver_demo::solve_input;
using skeleton_solver_demo::wheel_notches;

// The scales the spec writes as decimals, such as 0.6, are what a division only approximates.
inline constexpr double decimal_scale_tolerance = 1e-12;
// The spec gives 136.36 for a notch out from 150, rounded to two decimals.
inline constexpr double two_decimals_tolerance = 0.005;

enum class camera_call { opening_of_starting_input, opening_of_opened_case, unit, fit };

struct camera_row
{
    std::string name;
    solve_input input;
    canvas_size size;
    camera_call call{};
    camera expected;
};

enum class wheel_result { unmoved, zoomed };

struct wheel_row
{
    std::string name;
    solve_input input;
    double scale{};
    double turned{};
    double expected{};
    double tolerance{};
    wheel_result result{};
};

[[nodiscard]] solve_input make_points_input(std::vector<vector2> vertices);
[[nodiscard]] solve_input make_l_with_unmappable_vertices();
[[nodiscard]] canvas_size make_size(double width, double height);
[[nodiscard]] camera make_camera(camera_row const& row);
[[nodiscard]] canvas_view make_wheel_view(wheel_row const& row);
[[nodiscard]] std::vector<camera_row> make_camera_rows();
[[nodiscard]] std::vector<wheel_row> make_wheel_rows();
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

solve_input make_points_input(std::vector<vector2> vertices)
{
    return {.loops = {{.vertices = std::move(vertices), .weights = {}}},
            .perceptual_floor = std::nullopt,
            .noise_floor = std::nullopt,
            .winding = skeleton_solver::winding_policy::normalise};
}

canvas_size make_size(double width, double height)
{
    return {.width = canvas_width{width}, .height = canvas_height{height}};
}

solve_input make_l_with_unmappable_vertices()
{
    solve_input made = skeleton_solver_demo::make_starting_input();
    made.loops[0].vertices.push_back({.x = std::numeric_limits<double>::quiet_NaN(), .y = 5});
    made.loops[0].vertices.push_back({.x = 5, .y = std::numeric_limits<double>::infinity()});
    return made;
}

// The 800-unit L, whose box is 800 by 800 centred on (400, 400).
std::vector<camera_row> make_camera_rows()
{
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    constexpr double infinity = std::numeric_limits<double>::infinity();
    solve_input const l_shape = skeleton_solver_demo::make_starting_input();
    solve_input const l_with_unmappable_vertices = make_l_with_unmappable_vertices();
    solve_input const nothing_finite = make_points_input({{.x = not_a_number, .y = 1}, {.x = infinity, .y = 2}});
    solve_input const hole_beyond_the_outline = {
        .loops = {{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 4}, {.x = 4, .y = 4}, {.x = 4, .y = 0}}, .weights = {}},
                  {.vertices = {{.x = 1, .y = 1}, {.x = 20, .y = 2}, {.x = 2, .y = 1}}, .weights = {}}},
        .perceptual_floor = std::nullopt,
        .noise_floor = std::nullopt,
        .winding = skeleton_solver::winding_policy::normalise};
    return {
        {.name = "the_l_opens_at_unit_size_on_840_by_840",
         .input = l_shape,
         .size = make_size(840, 840),
         .call = camera_call::opening_of_starting_input,
         .expected = {.scale = points_per_length{1}, .centre = {.x = 400, .y = 400}}},
        {.name = "the_l_is_fitted_where_20_points_short_across",
         .input = l_shape,
         .size = make_size(839, 840),
         .call = camera_call::opening_of_starting_input,
         .expected = {.scale = points_per_length{0.839}, .centre = {.x = 400, .y = 400}}},
        {.name = "the_l_is_fitted_where_20_points_short_down",
         .input = l_shape,
         .size = make_size(840, 839),
         .call = camera_call::opening_of_starting_input,
         .expected = {.scale = points_per_length{0.839}, .centre = {.x = 400, .y = 400}}},
        {.name = "the_l_is_fitted_on_800_by_600",
         .input = l_shape,
         .size = make_size(800, 600),
         .call = camera_call::opening_of_starting_input,
         .expected = {.scale = points_per_length{0.6}, .centre = {.x = 400, .y = 400}}},
        {.name = "an_opened_case_is_fitted_where_it_would_fit_at_unit_size",
         .input = l_shape,
         .size = make_size(840, 840),
         .call = camera_call::opening_of_opened_case,
         .expected = {.scale = points_per_length{0.84}, .centre = {.x = 400, .y = 400}}},
        {.name = "unmappable_vertices_are_left_out_of_the_box",
         .input = l_with_unmappable_vertices,
         .size = make_size(840, 840),
         .call = camera_call::opening_of_starting_input,
         .expected = {.scale = points_per_length{1}, .centre = {.x = 400, .y = 400}}},
        {.name = "no_finite_vertex_opens_at_unit_size_on_the_origin",
         .input = nothing_finite,
         .size = make_size(100, 100),
         .call = camera_call::opening_of_starting_input,
         .expected = {.scale = points_per_length{1}, .centre = {.x = 0, .y = 0}}},
        {.name = "unit_size_of_the_l",
         .input = l_shape,
         .size = make_size(880, 880),
         .call = camera_call::unit,
         .expected = {.scale = points_per_length{1}, .centre = {.x = 400, .y = 400}}},
        {.name = "unit_size_with_no_finite_vertex",
         .input = nothing_finite,
         .size = make_size(880, 880),
         .call = camera_call::unit,
         .expected = {.scale = points_per_length{1}, .centre = {.x = 0, .y = 0}}},
        {.name = "fit_of_the_l_on_880_by_880",
         .input = l_shape,
         .size = make_size(880, 880),
         .call = camera_call::fit,
         .expected = {.scale = points_per_length{0.88}, .centre = {.x = 400, .y = 400}}},
        {.name = "fit_with_no_width_gives_way_to_the_height",
         .input = make_points_input({{.x = 3, .y = 0}, {.x = 3, .y = 10}}),
         .size = make_size(800, 600),
         .call = camera_call::fit,
         .expected = {.scale = points_per_length{48}, .centre = {.x = 3, .y = 5}}},
        {.name = "fit_with_no_height_gives_way_to_the_width",
         .input = make_points_input({{.x = 0, .y = 3}, {.x = 10, .y = 3}}),
         .size = make_size(800, 600),
         .call = camera_call::fit,
         .expected = {.scale = points_per_length{64}, .centre = {.x = 5, .y = 3}}},
        {.name = "fit_of_a_single_point_is_scale_one",
         .input = make_points_input({{.x = 3, .y = 4}}),
         .size = make_size(800, 600),
         .call = camera_call::fit,
         .expected = {.scale = points_per_length{1}, .centre = {.x = 3, .y = 4}}},
        {.name = "fit_with_no_finite_vertex_is_scale_one_on_the_origin",
         .input = nothing_finite,
         .size = make_size(800, 600),
         .call = camera_call::fit,
         .expected = {.scale = points_per_length{1}, .centre = {.x = 0, .y = 0}}},
        {.name = "fit_reads_the_holes_too",
         .input = hole_beyond_the_outline,
         .size = make_size(800, 600),
         .call = camera_call::fit,
         .expected = {.scale = points_per_length{32}, .centre = {.x = 10, .y = 2}}},
    };
}

// The L on 880 by 880 fits at 0.88, so the wheel's limits there are 0.0088 and 100.
std::vector<wheel_row> make_wheel_rows()
{
    solve_input const l_shape = skeleton_solver_demo::make_starting_input();
    solve_input const small_square =
        make_points_input({{.x = 0, .y = 0}, {.x = 0, .y = 80}, {.x = 80, .y = 80}, {.x = 80, .y = 0}});
    return {
        {.name = "in_stays_beyond_the_upper_limit",
         .input = l_shape,
         .scale = 150,
         .turned = 1,
         .expected = 150,
         .tolerance = 0,
         .result = wheel_result::unmoved},
        {.name = "out_from_beyond_the_upper_limit",
         .input = l_shape,
         .scale = 150,
         .turned = -1,
         .expected = 136.36,
         .tolerance = two_decimals_tolerance,
         .result = wheel_result::zoomed},
        {.name = "out_stays_beyond_the_lower_limit",
         .input = l_shape,
         .scale = 0.005,
         .turned = -1,
         .expected = 0.005,
         .tolerance = 0,
         .result = wheel_result::unmoved},
        {.name = "in_from_beyond_the_lower_limit",
         .input = l_shape,
         .scale = 0.005,
         .turned = 1,
         .expected = 0.0055,
         .tolerance = decimal_scale_tolerance,
         .result = wheel_result::zoomed},
        {.name = "in_by_a_notch",
         .input = l_shape,
         .scale = 1,
         .turned = 1,
         .expected = 1.1,
         .tolerance = decimal_scale_tolerance,
         .result = wheel_result::zoomed},
        {.name = "in_by_part_of_a_notch",
         .input = l_shape,
         .scale = 1,
         .turned = 0.5,
         .expected = 1.05,
         .tolerance = decimal_scale_tolerance,
         .result = wheel_result::zoomed},
        {.name = "out_by_part_of_a_notch",
         .input = l_shape,
         .scale = 1,
         .turned = -0.5,
         .expected = 1 / 1.05,
         .tolerance = decimal_scale_tolerance,
         .result = wheel_result::zoomed},
        {.name = "in_stops_at_the_upper_limit",
         .input = l_shape,
         .scale = 99.9,
         .turned = 1,
         .expected = 100,
         .tolerance = 0,
         .result = wheel_result::zoomed},
        {.name = "out_stops_at_the_lower_limit",
         .input = l_shape,
         .scale = 0.009,
         .turned = -1,
         .expected = 0.0088,
         .tolerance = decimal_scale_tolerance,
         .result = wheel_result::zoomed},
        {.name = "turned_by_nothing_stays",
         .input = l_shape,
         .scale = 3,
         .turned = 0,
         .expected = 3,
         .tolerance = 0,
         .result = wheel_result::unmoved},
        {.name = "upper_limit_follows_a_fit_above_one",
         .input = small_square,
         .scale = 850,
         .turned = 1,
         .expected = 880,
         .tolerance = decimal_scale_tolerance,
         .result = wheel_result::zoomed},
        {.name = "lower_limit_is_a_hundredth_of_one_where_the_fit_is_above_it",
         .input = small_square,
         .scale = 0.0105,
         .turned = -1,
         .expected = 0.01,
         .tolerance = decimal_scale_tolerance,
         .result = wheel_result::zoomed},
    };
}

camera make_camera(camera_row const& row)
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
    return {};
}

void check_camera(camera_row const& row)
{
    camera const made = make_camera(row);
    EXPECT_NEAR(made.scale.value, row.expected.scale.value, decimal_scale_tolerance);
    EXPECT_TRUE(have_same_bits("centre x", "expected centre x", made.centre.x, row.expected.centre.x));
    EXPECT_TRUE(have_same_bits("centre y", "expected centre y", made.centre.y, row.expected.centre.y));
}

canvas_view make_wheel_view(wheel_row const& row)
{
    return {.size = make_size(880, 880),
            .camera = {.scale = points_per_length{row.scale}, .centre = {.x = 400, .y = 400}}};
}

void check_wheel(wheel_row const& row)
{
    canvas_view const view = make_wheel_view(row);
    camera const turned =
        skeleton_solver_demo::zoom_by_wheel(row.input, view, {.x = 500, .y = 100}, wheel_notches{row.turned});
    EXPECT_NEAR(turned.scale.value, row.expected, row.tolerance);
    if (row.result == wheel_result::unmoved)
    {
        EXPECT_TRUE(have_same_bits("scale", "scale given", turned.scale.value, row.scale));
        EXPECT_TRUE(have_same_bits("centre x", "centre x given", turned.centre.x, view.camera.centre.x));
        EXPECT_TRUE(have_same_bits("centre y", "centre y given", turned.centre.y, view.camera.centre.y));
    }
}

// A notch's step is no dyadic fraction, so the point returns within a rounding.
void check_wheel_keeps_the_pointer_still()
{
    canvas_view const view{.size = make_size(880, 880),
                           .camera = {.scale = points_per_length{2}, .centre = {.x = 400, .y = 400}}};
    canvas_point const pointer{.x = 500, .y = 100};
    std::optional<vector2> const under = skeleton_solver_demo::map_to_caller(view, pointer);
    ASSERT_TRUE(under.has_value());
    camera const turned = skeleton_solver_demo::zoom_by_wheel(skeleton_solver_demo::make_starting_input(), view,
                                                              pointer, wheel_notches{3});
    std::optional<canvas_point> const still =
        skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = turned}, *under);
    ASSERT_TRUE(still.has_value());
    EXPECT_NEAR((*still).x, pointer.x, decimal_scale_tolerance * 1e3);
    EXPECT_NEAR((*still).y, pointer.y, decimal_scale_tolerance * 1e3);
}

// Canvas 3: the L on 880 by 880 has centre (400, 400), so (0, 0) is drawn at (40, 840).
void check_unit_size_worked_example()
{
    canvas_view const view{.size = make_size(880, 880),
                           .camera =
                               skeleton_solver_demo::make_unit_camera(skeleton_solver_demo::make_starting_input())};
    std::optional<canvas_point> const origin = skeleton_solver_demo::map_to_canvas(view, {.x = 0, .y = 0});
    ASSERT_TRUE(origin.has_value());
    EXPECT_TRUE(have_same_bits("x", "expected x", (*origin).x, 40));
    EXPECT_TRUE(have_same_bits("y", "expected y", (*origin).y, 840));
}
}
