#include "interactive_demo_fill_rows.h"

#include "interactive_demo_camera_rows.h"
#include "interactive_demo_edit_rows.h"

#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <limits>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::vector2;
using skeleton_solver_demo::canvas_height;
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::canvas_row;
using skeleton_solver_demo::canvas_view;
using skeleton_solver_demo::canvas_width;
using skeleton_solver_demo::fill_span;
using skeleton_solver_demo::input_loop;
using skeleton_solver_demo::points_per_length;
using skeleton_solver_demo::solve_input;
using skeleton_solver_demo::span_left;
using skeleton_solver_demo::span_right;

using x_range = std::pair<double, double>; // from the left to the right

inline constexpr double view_width = 40;
inline constexpr double view_height = 30;

[[nodiscard]] canvas_view make_centred_view(points_per_length scale);
[[nodiscard]] input_loop make_canvas_loop(std::vector<canvas_point> const& points);
[[nodiscard]] solve_input make_canvas_input(std::vector<std::vector<canvas_point>> const& loops);
[[nodiscard]] std::vector<canvas_point> make_rectangle(canvas_point top_left, canvas_point bottom_right);
void add_rows(std::vector<fill_span>& spans, int first, int last, std::vector<x_range> const& ranges);
[[nodiscard]] solve_input make_with_vertex_at(solve_input input, std::size_t loop, std::size_t vertex,
                                              vector2 position);
[[nodiscard]] fill_row make_clipped_row(std::string name, std::vector<canvas_point> const& rectangle,
                                        std::vector<fill_span> expected);

std::vector<fill_row> make_shape_fill_rows()
{
    canvas_view const view = make_centred_view(points_per_length{1});
    std::vector<fill_span> square_with_hole;
    add_rows(square_with_hole, 10, 12, {{10, 20}});
    add_rows(square_with_hole, 13, 16, {{10, 13}, {17, 20}});
    add_rows(square_with_hole, 17, 19, {{10, 20}});
    std::vector<fill_span> two_holes;
    add_rows(two_holes, 4, 9, {{4, 36}});
    add_rows(two_holes, 10, 15, {{4, 8}, {14, 22}, {30, 36}});
    add_rows(two_holes, 16, 23, {{4, 36}});
    std::vector<fill_span> bowtie;
    add_rows(bowtie, 10, 10, {{10, 10.5}, {19.5, 20}});
    add_rows(bowtie, 11, 11, {{10, 11.5}, {18.5, 20}});
    add_rows(bowtie, 12, 12, {{10, 12.5}, {17.5, 20}});
    add_rows(bowtie, 13, 13, {{10, 13.5}, {16.5, 20}});
    add_rows(bowtie, 14, 14, {{10, 14.5}, {15.5, 20}});
    add_rows(bowtie, 15, 15, {{10, 14.5}, {15.5, 20}});
    add_rows(bowtie, 16, 16, {{10, 13.5}, {16.5, 20}});
    add_rows(bowtie, 17, 17, {{10, 12.5}, {17.5, 20}});
    add_rows(bowtie, 18, 18, {{10, 11.5}, {18.5, 20}});
    add_rows(bowtie, 19, 19, {{10, 10.5}, {19.5, 20}});
    std::vector<fill_span> diamond;
    add_rows(diamond, 6, 6, {{19, 21}});
    add_rows(diamond, 7, 7, {{18, 22}});
    add_rows(diamond, 8, 8, {{17, 23}});
    add_rows(diamond, 9, 9, {{16, 24}});
    add_rows(diamond, 10, 10, {{15, 25}});
    add_rows(diamond, 11, 11, {{16, 24}});
    add_rows(diamond, 12, 12, {{17, 23}});
    add_rows(diamond, 13, 13, {{18, 22}});
    add_rows(diamond, 14, 14, {{19, 21}});
    std::vector<fill_span> rectangle_on_row_centres;
    add_rows(rectangle_on_row_centres, 10, 19, {{10, 20}});
    std::vector<fill_span> scaled_square;
    add_rows(scaled_square, 5, 24, {{10, 30}});
    return {
        {.name = "the_worked_square_with_a_hole",
         .input = make_canvas_input({make_rectangle({.x = 10, .y = 10}, {.x = 20, .y = 20}),
                                     make_rectangle({.x = 13, .y = 13}, {.x = 17, .y = 17})}),
         .view = view,
         .expected = square_with_hole},
        {.name = "two_holes",
         .input = make_canvas_input({make_rectangle({.x = 4, .y = 4}, {.x = 36, .y = 24}),
                                     make_rectangle({.x = 8, .y = 10}, {.x = 14, .y = 16}),
                                     make_rectangle({.x = 22, .y = 10}, {.x = 30, .y = 16})}),
         .view = view,
         .expected = two_holes},
        {.name = "a_crossing",
         .input = make_canvas_input({{{.x = 10, .y = 10}, {.x = 20, .y = 20}, {.x = 20, .y = 10}, {.x = 10, .y = 20}}}),
         .view = view,
         .expected = bowtie},
        {.name = "a_vertex_on_a_row",
         .input = make_canvas_input(
             {{{.x = 20, .y = 5.5}, {.x = 25, .y = 10.5}, {.x = 20, .y = 15.5}, {.x = 15, .y = 10.5}}}),
         .view = view,
         .expected = diamond},
        {.name = "a_horizontal_edge_on_a_row",
         .input = make_canvas_input({make_rectangle({.x = 10, .y = 10.5}, {.x = 20, .y = 20.5})}),
         .view = view,
         .expected = rectangle_on_row_centres},
        {.name = "by_the_cameras_scale_and_centre",
         .input = make_loops_input(
             {{.vertices = {{.x = -5, .y = -5}, {.x = 5, .y = -5}, {.x = 5, .y = 5}, {.x = -5, .y = 5}},
               .weights = {}}}),
         .view = {.size = view.size, .camera = {.scale = points_per_length{2}, .centre = {.x = 0, .y = 0}}},
         .expected = scaled_square},
    };
}

std::vector<fill_row> make_refused_fill_rows()
{
    canvas_view const view = make_centred_view(points_per_length{1});
    std::vector<canvas_point> const outline = make_rectangle({.x = 10, .y = 10}, {.x = 20, .y = 20});
    std::vector<canvas_point> const hole = make_rectangle({.x = 13, .y = 13}, {.x = 17, .y = 17});
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    constexpr double infinity = std::numeric_limits<double>::infinity();
    constexpr double huge = 1e300;
    constexpr double beyond_half_the_range = 1.5e308;
    solve_input const hole_with_unmappable_vertex =
        make_with_vertex_at(make_canvas_input({outline, hole}), 1, 2, {.x = not_a_number, .y = 5});
    solve_input const outline_with_unmappable_vertex =
        make_with_vertex_at(make_canvas_input({outline, hole}), 0, 1, {.x = 5, .y = infinity});
    std::vector<fill_span> filling_the_canvas;
    add_rows(filling_the_canvas, 0, 29, {{0, 40}});
    std::vector<fill_span> clipped_top_left;
    add_rows(clipped_top_left, 0, 4, {{0, 10}});
    std::vector<fill_span> clipped_bottom_right;
    add_rows(clipped_bottom_right, 25, 29, {{30, 40}});
    return {
        {.name = "nothing_where_a_hole_has_an_unmappable_vertex",
         .input = hole_with_unmappable_vertex,
         .view = view,
         .expected = {}},
        {.name = "nothing_where_the_outline_has_an_unmappable_vertex",
         .input = outline_with_unmappable_vertex,
         .view = view,
         .expected = {}},
        {.name = "nothing_for_no_loops", .input = make_loops_input({}), .view = view, .expected = {}},
        {.name = "nothing_for_loops_that_enclose_nothing",
         .input = make_canvas_input({{{.x = 10, .y = 10}}, {{.x = 10, .y = 10}, {.x = 20, .y = 20}}, {}}),
         .view = view,
         .expected = {}},
        {.name = "nothing_on_a_canvas_with_no_size",
         .input = make_canvas_input({outline, hole}),
         .view = {.size = make_size(canvas_width{0}, canvas_height{0}), .camera = view.camera},
         .expected = {}},
        {.name = "nothing_on_a_canvas_that_is_not_a_number_wide",
         .input = make_canvas_input({outline, hole}),
         .view = {.size = make_size(canvas_width{not_a_number}, canvas_height{view_height}), .camera = view.camera},
         .expected = {}},
        {.name = "nothing_where_the_camera_has_scale_zero",
         .input = make_canvas_input({outline, hole}),
         .view = make_centred_view(points_per_length{0}),
         .expected = {}},
        make_clipped_row("nothing_of_a_shape_right_of_the_canvas",
                         make_rectangle({.x = 50, .y = 5}, {.x = 60, .y = 15}), {}),
        make_clipped_row("nothing_of_a_shape_below_the_canvas", make_rectangle({.x = 10, .y = 40}, {.x = 20, .y = 50}),
                         {}),
        make_clipped_row("nothing_of_a_shape_above_the_canvas",
                         make_rectangle({.x = 10, .y = -20}, {.x = 20, .y = -10}), {}),
        make_clipped_row("a_shape_cut_by_the_top_and_left_of_the_canvas",
                         make_rectangle({.x = -10, .y = -5}, {.x = 10, .y = 5}), clipped_top_left),
        make_clipped_row("a_shape_cut_by_the_bottom_and_right_of_the_canvas",
                         make_rectangle({.x = 30, .y = 25}, {.x = 50, .y = 40}), clipped_bottom_right),
        {.name = "a_shape_far_larger_than_the_canvas",
         .input = make_loops_input(
             {{.vertices =
                   {{.x = -huge, .y = -huge}, {.x = huge, .y = -huge}, {.x = huge, .y = huge}, {.x = -huge, .y = huge}},
               .weights = {}}}),
         .view = view,
         .expected = filling_the_canvas},
        {.name = "a_shape_whose_ends_are_too_far_apart_to_subtract",
         .input = make_loops_input({{.vertices = {{.x = -beyond_half_the_range, .y = -beyond_half_the_range},
                                                  {.x = beyond_half_the_range, .y = -beyond_half_the_range},
                                                  {.x = beyond_half_the_range, .y = beyond_half_the_range},
                                                  {.x = -beyond_half_the_range, .y = beyond_half_the_range}},
                                     .weights = {}}}),
         .view = view,
         .expected = filling_the_canvas},
    };
}

canvas_view make_centred_view(points_per_length scale)
{
    return {.size = make_size(canvas_width{view_width}, canvas_height{view_height}),
            .camera = {.scale = scale, .centre = {.x = view_width / 2, .y = view_height / 2}}};
}

input_loop make_canvas_loop(std::vector<canvas_point> const& points)
{
    std::vector<vector2> vertices;
    for (canvas_point const& point : points)
    {
        vertices.push_back({.x = point.x, .y = view_height - point.y});
    }
    return {.vertices = std::move(vertices), .weights = {}};
}

solve_input make_canvas_input(std::vector<std::vector<canvas_point>> const& loops)
{
    std::vector<input_loop> made;
    for (std::vector<canvas_point> const& points : loops)
    {
        made.push_back(make_canvas_loop(points));
    }
    return make_loops_input(std::move(made));
}

std::vector<canvas_point> make_rectangle(canvas_point top_left, canvas_point bottom_right)
{
    return {top_left, {.x = bottom_right.x, .y = top_left.y}, bottom_right, {.x = top_left.x, .y = bottom_right.y}};
}

void add_rows(std::vector<fill_span>& spans, int first, int last, std::vector<x_range> const& ranges)
{
    for (int row = first; row <= last; ++row)
    {
        for (x_range const& range : ranges)
        {
            spans.push_back(
                {.row = canvas_row{row}, .left = span_left{range.first}, .right = span_right{range.second}});
        }
    }
}

solve_input make_with_vertex_at(solve_input input, std::size_t loop, std::size_t vertex, vector2 position)
{
    input.loops[loop].vertices[vertex] = position;
    return input;
}

fill_row make_clipped_row(std::string name, std::vector<canvas_point> const& rectangle, std::vector<fill_span> expected)
{
    return {.name = std::move(name),
            .input = make_canvas_input({rectangle}),
            .view = make_centred_view(points_per_length{1}),
            .expected = std::move(expected)};
}
}
