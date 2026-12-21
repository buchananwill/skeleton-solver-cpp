#include "interactive_demo_camera_rows.h"

#include "interactive_demo_edit_rows.h"

#include <skeleton_solver/vector2.h>

#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/solve_input.h>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::vector2;
using skeleton_solver_demo::camera;
using skeleton_solver_demo::canvas_height;
using skeleton_solver_demo::canvas_width;
using skeleton_solver_demo::points_per_length;
using skeleton_solver_demo::solve_input;

[[nodiscard]] solve_input make_l_with_unmappable_vertices();

solve_input make_points_input(std::vector<vector2> vertices)
{
    return make_loops_input({{.vertices = std::move(vertices), .weights = {}}});
}

skeleton_solver_demo::canvas_size make_size(canvas_width width, canvas_height height)
{
    return {.width = width, .height = height};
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
    solve_input const no_loops = make_loops_input({});
    solve_input const hole_beyond_the_outline = make_loops_input(
        {{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 4}, {.x = 4, .y = 4}, {.x = 4, .y = 0}}, .weights = {}},
         {.vertices = {{.x = 1, .y = 1}, {.x = 20, .y = 2}, {.x = 2, .y = 1}}, .weights = {}}});
    solve_input const overflowing_extent = make_points_input({{.x = -1e308, .y = 0}, {.x = 1e308, .y = 0}});
    solve_input const tiny_extent = make_points_input({{.x = 0, .y = 0}, {.x = 1e-320, .y = 0}});
    solve_input const point_beyond_half_the_range = make_points_input({{.x = 1.5e308, .y = 1.5e308}});
    return {
        {.name = "the_l_opens_at_unit_size_on_840_by_840",
         .input = l_shape,
         .size = make_size(canvas_width{840}, canvas_height{840}),
         .call = camera_call::opening_of_starting_input,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 400, .y = 400}}},
        {.name = "the_l_is_fitted_where_20_points_short_across",
         .input = l_shape,
         .size = make_size(canvas_width{839}, canvas_height{840}),
         .call = camera_call::opening_of_starting_input,
         .expected = camera{.scale = points_per_length{0.839}, .centre = {.x = 400, .y = 400}}},
        {.name = "the_l_is_fitted_where_20_points_short_down",
         .input = l_shape,
         .size = make_size(canvas_width{840}, canvas_height{839}),
         .call = camera_call::opening_of_starting_input,
         .expected = camera{.scale = points_per_length{0.839}, .centre = {.x = 400, .y = 400}}},
        {.name = "the_l_is_fitted_on_800_by_600",
         .input = l_shape,
         .size = make_size(canvas_width{800}, canvas_height{600}),
         .call = camera_call::opening_of_starting_input,
         .expected = camera{.scale = points_per_length{0.6}, .centre = {.x = 400, .y = 400}}},
        {.name = "an_opened_case_is_fitted_where_it_would_fit_at_unit_size",
         .input = l_shape,
         .size = make_size(canvas_width{840}, canvas_height{840}),
         .call = camera_call::opening_of_opened_case,
         .expected = camera{.scale = points_per_length{0.84}, .centre = {.x = 400, .y = 400}}},
        {.name = "unmappable_vertices_are_left_out_of_the_box",
         .input = l_with_unmappable_vertices,
         .size = make_size(canvas_width{840}, canvas_height{840}),
         .call = camera_call::opening_of_starting_input,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 400, .y = 400}}},
        {.name = "no_finite_vertex_opens_at_unit_size_on_the_origin",
         .input = nothing_finite,
         .size = make_size(canvas_width{100}, canvas_height{100}),
         .call = camera_call::opening_of_starting_input,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 0, .y = 0}}},
        {.name = "no_loops_open_at_unit_size_on_the_origin",
         .input = no_loops,
         .size = make_size(canvas_width{100}, canvas_height{100}),
         .call = camera_call::opening_of_starting_input,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 0, .y = 0}}},
        {.name = "no_vertices_in_the_loop_open_at_unit_size_on_the_origin",
         .input = make_loops_input({{.vertices = {}, .weights = {}}}),
         .size = make_size(canvas_width{100}, canvas_height{100}),
         .call = camera_call::opening_of_starting_input,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 0, .y = 0}}},
        {.name = "unit_size_of_the_l",
         .input = l_shape,
         .size = make_size(canvas_width{880}, canvas_height{880}),
         .call = camera_call::unit,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 400, .y = 400}}},
        {.name = "unit_size_with_no_finite_vertex",
         .input = nothing_finite,
         .size = make_size(canvas_width{880}, canvas_height{880}),
         .call = camera_call::unit,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 0, .y = 0}}},
        {.name = "unit_size_of_an_overflowing_extent_is_centred",
         .input = overflowing_extent,
         .size = make_size(canvas_width{880}, canvas_height{880}),
         .call = camera_call::unit,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 0, .y = 0}}},
        {.name = "fit_of_the_l_on_880_by_880",
         .input = l_shape,
         .size = make_size(canvas_width{880}, canvas_height{880}),
         .call = camera_call::fit,
         .expected = camera{.scale = points_per_length{0.88}, .centre = {.x = 400, .y = 400}}},
        {.name = "fit_with_no_width_gives_way_to_the_height",
         .input = make_points_input({{.x = 3, .y = 0}, {.x = 3, .y = 10}}),
         .size = make_size(canvas_width{800}, canvas_height{600}),
         .call = camera_call::fit,
         .expected = camera{.scale = points_per_length{48}, .centre = {.x = 3, .y = 5}}},
        {.name = "fit_with_no_height_gives_way_to_the_width",
         .input = make_points_input({{.x = 0, .y = 3}, {.x = 10, .y = 3}}),
         .size = make_size(canvas_width{800}, canvas_height{600}),
         .call = camera_call::fit,
         .expected = camera{.scale = points_per_length{64}, .centre = {.x = 5, .y = 3}}},
        {.name = "fit_of_a_single_point_is_scale_one",
         .input = make_points_input({{.x = 3, .y = 4}}),
         .size = make_size(canvas_width{800}, canvas_height{600}),
         .call = camera_call::fit,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 3, .y = 4}}},
        {.name = "fit_of_a_point_beyond_half_the_range_keeps_a_finite_centre",
         .input = point_beyond_half_the_range,
         .size = make_size(canvas_width{800}, canvas_height{600}),
         .call = camera_call::fit,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 1.5e308, .y = 1.5e308}}},
        {.name = "fit_with_no_finite_vertex_is_scale_one_on_the_origin",
         .input = nothing_finite,
         .size = make_size(canvas_width{800}, canvas_height{600}),
         .call = camera_call::fit,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 0, .y = 0}}},
        {.name = "fit_with_no_loops_is_scale_one_on_the_origin",
         .input = no_loops,
         .size = make_size(canvas_width{800}, canvas_height{600}),
         .call = camera_call::fit,
         .expected = camera{.scale = points_per_length{1}, .centre = {.x = 0, .y = 0}}},
        {.name = "fit_reads_the_holes_too",
         .input = hole_beyond_the_outline,
         .size = make_size(canvas_width{800}, canvas_height{600}),
         .call = camera_call::fit,
         .expected = camera{.scale = points_per_length{32}, .centre = {.x = 10, .y = 2}}},
        {.name = "a_zero_size_canvas_gives_no_fit",
         .input = l_shape,
         .size = make_size(canvas_width{0}, canvas_height{0}),
         .call = camera_call::fit,
         .expected = std::nullopt},
        {.name = "a_zero_width_canvas_gives_no_fit",
         .input = l_shape,
         .size = make_size(canvas_width{0}, canvas_height{600}),
         .call = camera_call::fit,
         .expected = std::nullopt},
        {.name = "a_zero_height_canvas_gives_no_fit",
         .input = l_shape,
         .size = make_size(canvas_width{800}, canvas_height{0}),
         .call = camera_call::fit,
         .expected = std::nullopt},
        {.name = "a_negative_canvas_gives_no_fit",
         .input = l_shape,
         .size = make_size(canvas_width{-800}, canvas_height{600}),
         .call = camera_call::fit,
         .expected = std::nullopt},
        {.name = "a_canvas_that_is_not_a_number_gives_no_fit",
         .input = l_shape,
         .size = make_size(canvas_width{800}, canvas_height{not_a_number}),
         .call = camera_call::fit,
         .expected = std::nullopt},
        {.name = "a_zero_size_canvas_gives_no_fit_of_a_single_point",
         .input = make_points_input({{.x = 3, .y = 4}}),
         .size = make_size(canvas_width{0}, canvas_height{0}),
         .call = camera_call::fit,
         .expected = std::nullopt},
        {.name = "a_zero_size_canvas_gives_no_opening_of_the_starting_input",
         .input = l_shape,
         .size = make_size(canvas_width{0}, canvas_height{0}),
         .call = camera_call::opening_of_starting_input,
         .expected = std::nullopt},
        {.name = "a_zero_size_canvas_gives_no_opening_of_an_opened_case",
         .input = l_shape,
         .size = make_size(canvas_width{0}, canvas_height{0}),
         .call = camera_call::opening_of_opened_case,
         .expected = std::nullopt},
        {.name = "an_overflowing_extent_gives_no_fit",
         .input = overflowing_extent,
         .size = make_size(canvas_width{880}, canvas_height{880}),
         .call = camera_call::fit,
         .expected = std::nullopt},
        {.name = "an_extent_beyond_what_the_canvas_can_scale_gives_no_fit",
         .input = tiny_extent,
         .size = make_size(canvas_width{880}, canvas_height{880}),
         .call = camera_call::fit,
         .expected = std::nullopt},
    };
}
}
