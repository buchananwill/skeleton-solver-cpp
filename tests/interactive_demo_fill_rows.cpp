#include "interactive_demo_fill_rows.h"

#include "interactive_demo_camera_rows.h"
#include "interactive_demo_edit_rows.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <limits>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/selection.h>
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
using skeleton_solver_demo::loop_vertex;
using skeleton_solver_demo::points_per_length;
using skeleton_solver_demo::solve_input;
using skeleton_solver_demo::span_left;
using skeleton_solver_demo::span_right;

using run_length = skeleton_solver::strong_value<struct run_length_tag, int>;

struct x_range
{
    span_left left;
    span_right right;
};

// The rows from first, each of them the same spans.
struct row_band
{
    canvas_row first;
    run_length rows{1};
    std::vector<x_range> ranges;
};

inline constexpr double view_width = 40;
inline constexpr double view_height = 30;
inline constexpr double huge = 1e300;
inline constexpr double beyond_half_the_range = 1.5e308;
inline constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
inline constexpr double infinity = std::numeric_limits<double>::infinity();

static_assert(static_cast<std::size_t>(comb_edges) * 2048 == skeleton_solver_demo::max_fill_crossings,
              "the comb at 2048 rows takes exactly the crossings the limit allows");

[[nodiscard]] canvas_view make_centred_view(points_per_length scale);
[[nodiscard]] canvas_view make_view_of_height(canvas_height height);
[[nodiscard]] input_loop make_canvas_loop(std::vector<canvas_point> const& points);
[[nodiscard]] solve_input make_canvas_input(std::vector<std::vector<canvas_point>> const& loops);
[[nodiscard]] solve_input make_square_input(double half_side);
[[nodiscard]] std::vector<canvas_point> make_rectangle(canvas_point top_left, canvas_point bottom_right);
[[nodiscard]] std::vector<fill_span> make_spans(std::vector<row_band> const& bands);
[[nodiscard]] std::vector<fill_span> make_full_width_spans(int rows);
void append_band(row_band const& band, std::vector<fill_span>& spans);
[[nodiscard]] solve_input make_with_vertex_at(solve_input input, loop_vertex vertex, vector2 position);
[[nodiscard]] fill_row make_clipped_row(std::string name, std::vector<canvas_point> const& rectangle,
                                        std::vector<fill_span> expected);
[[nodiscard]] fill_row make_height_row(std::string name, canvas_height height, std::vector<fill_span> expected);

std::vector<fill_row> make_shape_fill_rows()
{
    canvas_view const view = make_centred_view(points_per_length{1});
    std::vector<fill_span> const square_with_hole = make_spans({
        {.first = canvas_row{10}, .rows = run_length{3}, .ranges = {{.left = span_left{10}, .right = span_right{20}}}},
        {.first = canvas_row{13},
         .rows = run_length{4},
         .ranges = {{.left = span_left{10}, .right = span_right{13}},
                    {.left = span_left{17}, .right = span_right{20}}}},
        {.first = canvas_row{17}, .rows = run_length{3}, .ranges = {{.left = span_left{10}, .right = span_right{20}}}},
    });
    std::vector<fill_span> const two_holes = make_spans({
        {.first = canvas_row{4}, .rows = run_length{6}, .ranges = {{.left = span_left{4}, .right = span_right{36}}}},
        {.first = canvas_row{10},
         .rows = run_length{6},
         .ranges = {{.left = span_left{4}, .right = span_right{8}},
                    {.left = span_left{14}, .right = span_right{22}},
                    {.left = span_left{30}, .right = span_right{36}}}},
        {.first = canvas_row{16}, .rows = run_length{8}, .ranges = {{.left = span_left{4}, .right = span_right{36}}}},
    });
    std::vector<fill_span> const bowtie = make_spans({
        {.first = canvas_row{10},
         .ranges = {{.left = span_left{10}, .right = span_right{10.5}},
                    {.left = span_left{19.5}, .right = span_right{20}}}},
        {.first = canvas_row{11},
         .ranges = {{.left = span_left{10}, .right = span_right{11.5}},
                    {.left = span_left{18.5}, .right = span_right{20}}}},
        {.first = canvas_row{12},
         .ranges = {{.left = span_left{10}, .right = span_right{12.5}},
                    {.left = span_left{17.5}, .right = span_right{20}}}},
        {.first = canvas_row{13},
         .ranges = {{.left = span_left{10}, .right = span_right{13.5}},
                    {.left = span_left{16.5}, .right = span_right{20}}}},
        {.first = canvas_row{14},
         .rows = run_length{2},
         .ranges = {{.left = span_left{10}, .right = span_right{14.5}},
                    {.left = span_left{15.5}, .right = span_right{20}}}},
        {.first = canvas_row{16},
         .ranges = {{.left = span_left{10}, .right = span_right{13.5}},
                    {.left = span_left{16.5}, .right = span_right{20}}}},
        {.first = canvas_row{17},
         .ranges = {{.left = span_left{10}, .right = span_right{12.5}},
                    {.left = span_left{17.5}, .right = span_right{20}}}},
        {.first = canvas_row{18},
         .ranges = {{.left = span_left{10}, .right = span_right{11.5}},
                    {.left = span_left{18.5}, .right = span_right{20}}}},
        {.first = canvas_row{19},
         .ranges = {{.left = span_left{10}, .right = span_right{10.5}},
                    {.left = span_left{19.5}, .right = span_right{20}}}},
    });
    std::vector<fill_span> const diamond = make_spans({
        {.first = canvas_row{6}, .ranges = {{.left = span_left{19}, .right = span_right{21}}}},
        {.first = canvas_row{7}, .ranges = {{.left = span_left{18}, .right = span_right{22}}}},
        {.first = canvas_row{8}, .ranges = {{.left = span_left{17}, .right = span_right{23}}}},
        {.first = canvas_row{9}, .ranges = {{.left = span_left{16}, .right = span_right{24}}}},
        {.first = canvas_row{10}, .ranges = {{.left = span_left{15}, .right = span_right{25}}}},
        {.first = canvas_row{11}, .ranges = {{.left = span_left{16}, .right = span_right{24}}}},
        {.first = canvas_row{12}, .ranges = {{.left = span_left{17}, .right = span_right{23}}}},
        {.first = canvas_row{13}, .ranges = {{.left = span_left{18}, .right = span_right{22}}}},
        {.first = canvas_row{14}, .ranges = {{.left = span_left{19}, .right = span_right{21}}}},
    });
    std::vector<fill_span> const rectangle_on_row_centres =
        make_spans({{.first = canvas_row{10},
                     .rows = run_length{10},
                     .ranges = {{.left = span_left{10}, .right = span_right{20}}}}});
    std::vector<fill_span> const scaled_square =
        make_spans({{.first = canvas_row{5},
                     .rows = run_length{20},
                     .ranges = {{.left = span_left{10}, .right = span_right{30}}}}});
    std::vector<fill_span> const diagonal_of_y_ends_too_far_apart =
        make_spans({{.first = canvas_row{0},
                     .rows = run_length{30},
                     .ranges = {{.left = span_left{0}, .right = span_right{20}}}}});
    std::vector<fill_span> const diagonal_of_x_ends_too_far_apart = make_spans({
        {.first = canvas_row{1}, .rows = run_length{15}, .ranges = {{.left = span_left{0}, .right = span_right{20}}}},
        {.first = canvas_row{16}, .rows = run_length{14}, .ranges = {{.left = span_left{20}, .right = span_right{40}}}},
    });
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
         .input = make_points_input({{.x = -5, .y = -5}, {.x = 5, .y = -5}, {.x = 5, .y = 5}, {.x = -5, .y = 5}}),
         .view = {.size = view.size, .camera = {.scale = points_per_length{2}, .centre = {.x = 0, .y = 0}}},
         .expected = scaled_square},
        {.name = "a_diagonal_whose_y_ends_are_too_far_apart_to_subtract",
         .input = make_canvas_input({{{.x = 0, .y = -beyond_half_the_range},
                                      {.x = 40, .y = beyond_half_the_range},
                                      {.x = 0, .y = beyond_half_the_range}}}),
         .view = view,
         .expected = diagonal_of_y_ends_too_far_apart},
        {.name = "a_diagonal_whose_x_ends_are_too_far_apart_to_subtract",
         .input = make_canvas_input({{{.x = -beyond_half_the_range, .y = 1},
                                      {.x = beyond_half_the_range, .y = 30},
                                      {.x = 20, .y = 30},
                                      {.x = 20, .y = 1}}}),
         .view = view,
         .expected = diagonal_of_x_ends_too_far_apart},
    };
}

std::vector<fill_row> make_refused_fill_rows()
{
    canvas_view const view = make_centred_view(points_per_length{1});
    std::vector<canvas_point> const outline = make_rectangle({.x = 10, .y = 10}, {.x = 20, .y = 20});
    std::vector<canvas_point> const hole = make_rectangle({.x = 13, .y = 13}, {.x = 17, .y = 17});
    solve_input const hole_with_unmappable_vertex =
        make_with_vertex_at(make_canvas_input({outline, hole}),
                            {.loop = skeleton_solver::loop_index{1}, .vertex = skeleton_solver::input_vertex_index{2}},
                            {.x = not_a_number, .y = 5});
    solve_input const outline_with_unmappable_vertex =
        make_with_vertex_at(make_canvas_input({outline, hole}),
                            {.loop = skeleton_solver::loop_index{0}, .vertex = skeleton_solver::input_vertex_index{1}},
                            {.x = 5, .y = infinity});
    solve_input const hole_and_outline = make_canvas_input({outline, hole});
    std::vector<fill_span> const clipped_top_left = make_spans(
        {{.first = canvas_row{0}, .rows = run_length{5}, .ranges = {{.left = span_left{0}, .right = span_right{10}}}}});
    std::vector<fill_span> const clipped_bottom_right =
        make_spans({{.first = canvas_row{25},
                     .rows = run_length{5},
                     .ranges = {{.left = span_left{30}, .right = span_right{40}}}}});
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
         .input = hole_and_outline,
         .view = {.size = make_size(canvas_width{0}, canvas_height{0}), .camera = view.camera},
         .expected = {}},
        {.name = "nothing_on_a_canvas_that_is_not_a_number_wide",
         .input = hole_and_outline,
         .view = {.size = make_size(canvas_width{not_a_number}, canvas_height{view_height}), .camera = view.camera},
         .expected = {}},
        {.name = "nothing_on_an_infinitely_wide_canvas",
         .input = hole_and_outline,
         .view = {.size = make_size(canvas_width{infinity}, canvas_height{view_height}), .camera = view.camera},
         .expected = {}},
        {.name = "nothing_on_a_canvas_of_negative_width",
         .input = hole_and_outline,
         .view = {.size = make_size(canvas_width{-view_width}, canvas_height{view_height}), .camera = view.camera},
         .expected = {}},
        {.name = "nothing_where_the_camera_has_scale_zero",
         .input = hole_and_outline,
         .view = make_centred_view(points_per_length{0}),
         .expected = {}},
        {.name = "nothing_where_the_camera_has_a_scale_that_is_not_a_number",
         .input = hole_and_outline,
         .view = make_centred_view(points_per_length{not_a_number}),
         .expected = {}},
        {.name = "nothing_where_the_camera_has_an_infinite_scale",
         .input = hole_and_outline,
         .view = make_centred_view(points_per_length{infinity}),
         .expected = {}},
        {.name = "nothing_where_the_camera_has_a_negative_scale",
         .input = hole_and_outline,
         .view = make_centred_view(points_per_length{-1}),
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
         .input = make_square_input(huge),
         .view = view,
         .expected = make_full_width_spans(30)},
        {.name = "a_shape_whose_ends_are_too_far_apart_to_subtract",
         .input = make_square_input(beyond_half_the_range),
         .view = view,
         .expected = make_full_width_spans(30)},
    };
}

std::vector<fill_row> make_height_fill_rows()
{
    return {
        make_height_row("nothing_on_a_canvas_four_tenths_tall", canvas_height{0.4}, {}),
        make_height_row("nothing_on_a_canvas_half_a_point_tall", canvas_height{0.5}, {}),
        make_height_row("one_row_on_a_canvas_six_tenths_tall", canvas_height{0.6}, make_full_width_spans(1)),
        make_height_row("30_rows_on_a_canvas_30_and_four_tenths_tall", canvas_height{30.4}, make_full_width_spans(30)),
        make_height_row("30_rows_on_a_canvas_30_and_a_half_tall", canvas_height{30.5}, make_full_width_spans(30)),
        make_height_row("31_rows_on_a_canvas_30_and_six_tenths_tall", canvas_height{30.6}, make_full_width_spans(31)),
        make_height_row("nothing_on_a_canvas_that_is_not_a_number_tall", canvas_height{not_a_number}, {}),
        make_height_row("nothing_on_an_infinitely_tall_canvas", canvas_height{infinity}, {}),
        make_height_row("nothing_on_a_canvas_of_negative_height", canvas_height{-view_height}, {}),
        make_height_row("nothing_on_a_canvas_with_more_rows_than_an_int", canvas_height{1e10}, {}),
        make_height_row("nothing_on_a_canvas_one_row_past_an_int", canvas_height{2147483648.0}, {}),
    };
}

std::vector<fill_row> make_tall_fill_rows()
{
    constexpr double billion = 1e9;
    canvas_view const view = {
        .size = make_size(canvas_width{view_width}, canvas_height{billion}),
        .camera = {.scale = points_per_length{1}, .centre = {.x = view_width / 2, .y = billion / 2}}};
    std::vector<fill_span> const small_shape_on_the_tall_canvas =
        make_spans({{.first = canvas_row{10},
                     .rows = run_length{10},
                     .ranges = {{.left = span_left{10}, .right = span_right{20}}}}});
    return {
        {.name = "nothing_where_a_canvas_a_billion_rows_tall_is_crossed_beyond_the_limit",
         .input = make_points_input(
             {{.x = 10, .y = 10}, {.x = 20, .y = 10}, {.x = 20, .y = billion - 10}, {.x = 10, .y = billion - 10}}),
         .view = view,
         .expected = {}},
        {.name = "a_small_shape_on_a_canvas_a_billion_rows_tall",
         .input = make_points_input({{.x = 10, .y = billion - 20},
                                     {.x = 20, .y = billion - 20},
                                     {.x = 20, .y = billion - 10},
                                     {.x = 10, .y = billion - 10}}),
         .view = view,
         .expected = small_shape_on_the_tall_canvas},
    };
}

std::vector<comb_row> make_comb_rows()
{
    return {
        {.name = "below_the_limit_by_a_row_is_filled", .height = canvas_height{2047}, .rows_filled = 2047},
        {.name = "at_the_limit_is_filled", .height = canvas_height{2048}, .rows_filled = 2048},
        {.name = "above_the_limit_by_a_row_is_nothing", .height = canvas_height{2049}, .rows_filled = 0},
    };
}

solve_input make_comb_input(canvas_height height)
{
    std::vector<vector2> vertices;
    for (int edge = 0; edge < comb_edges; ++edge)
    {
        double const x = edge + 0.5;
        bool const is_rising = edge % 2 == 0;
        vertices.push_back({.x = x, .y = is_rising ? 0 : height.value});
        vertices.push_back({.x = x, .y = is_rising ? height.value : 0});
    }
    return make_points_input(std::move(vertices));
}

canvas_view make_comb_view(canvas_height height)
{
    return {.size = make_size(canvas_width{comb_edges}, height),
            .camera = {.scale = points_per_length{1}, .centre = {.x = comb_edges / 2.0, .y = height.value / 2}}};
}

canvas_view make_centred_view(points_per_length scale)
{
    return {.size = make_size(canvas_width{view_width}, canvas_height{view_height}),
            .camera = {.scale = scale, .centre = {.x = view_width / 2, .y = view_height / 2}}};
}

canvas_view make_view_of_height(canvas_height height)
{
    return {.size = make_size(canvas_width{view_width}, height),
            .camera = make_centred_view(points_per_length{1}).camera};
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

solve_input make_square_input(double half_side)
{
    return make_points_input({{.x = -half_side, .y = -half_side},
                              {.x = half_side, .y = -half_side},
                              {.x = half_side, .y = half_side},
                              {.x = -half_side, .y = half_side}});
}

std::vector<canvas_point> make_rectangle(canvas_point top_left, canvas_point bottom_right)
{
    return {top_left, {.x = bottom_right.x, .y = top_left.y}, bottom_right, {.x = top_left.x, .y = bottom_right.y}};
}

std::vector<fill_span> make_spans(std::vector<row_band> const& bands)
{
    std::vector<fill_span> spans;
    for (row_band const& band : bands)
    {
        append_band(band, spans);
    }
    return spans;
}

std::vector<fill_span> make_full_width_spans(int rows)
{
    return make_spans({{.first = canvas_row{0},
                        .rows = run_length{rows},
                        .ranges = {{.left = span_left{0}, .right = span_right{view_width}}}}});
}

void append_band(row_band const& band, std::vector<fill_span>& spans)
{
    for (int at = 0; at < band.rows.value; ++at)
    {
        for (x_range const& range : band.ranges)
        {
            spans.push_back({.row = canvas_row{band.first.value + at}, .left = range.left, .right = range.right});
        }
    }
}

solve_input make_with_vertex_at(solve_input input, loop_vertex vertex, vector2 position)
{
    input.loops[static_cast<std::size_t>(vertex.loop.value)].vertices[static_cast<std::size_t>(vertex.vertex.value)] =
        position;
    return input;
}

fill_row make_clipped_row(std::string name, std::vector<canvas_point> const& rectangle, std::vector<fill_span> expected)
{
    return {.name = std::move(name),
            .input = make_canvas_input({rectangle}),
            .view = make_centred_view(points_per_length{1}),
            .expected = std::move(expected)};
}

fill_row make_height_row(std::string name, canvas_height height, std::vector<fill_span> expected)
{
    return {.name = std::move(name),
            .input = make_square_input(huge),
            .view = make_view_of_height(height),
            .expected = std::move(expected)};
}
}
