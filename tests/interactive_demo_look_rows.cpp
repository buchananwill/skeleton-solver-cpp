#include "interactive_demo_look_rows.h"

#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::dot_radius;
using skeleton_solver_demo::element_class;
using skeleton_solver_demo::stroke_width;

inline constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
inline constexpr double infinity = std::numeric_limits<double>::infinity();

std::vector<size_row> make_size_rows()
{
    return {
        {.name = "outline",
         .drawn_as = element_class::outline,
         .stroke = stroke_width{2},
         .dot = dot_radius{4},
         .selected_dot = selected_dot_radius{7}},
        {.name = "hole",
         .drawn_as = element_class::hole,
         .stroke = stroke_width{2},
         .dot = dot_radius{4},
         .selected_dot = selected_dot_radius{7}},
        {.name = "vertex_has_no_stroke",
         .drawn_as = element_class::vertex,
         .stroke = stroke_width{0},
         .dot = dot_radius{7},
         .selected_dot = selected_dot_radius{7}},
        {.name = "skeleton",
         .drawn_as = element_class::skeleton,
         .stroke = stroke_width{1.5},
         .dot = dot_radius{4},
         .selected_dot = selected_dot_radius{7}},
        {.name = "open",
         .drawn_as = element_class::open,
         .stroke = stroke_width{1.5},
         .dot = dot_radius{4},
         .selected_dot = selected_dot_radius{7}},
        {.name = "unresolved",
         .drawn_as = element_class::unresolved,
         .stroke = stroke_width{1.5},
         .dot = dot_radius{4},
         .selected_dot = selected_dot_radius{7}},
        {.name = "culled",
         .drawn_as = element_class::culled,
         .stroke = stroke_width{1.5},
         .dot = dot_radius{4},
         .selected_dot = selected_dot_radius{7}},
        {.name = "newly_targeted",
         .drawn_as = element_class::newly_targeted,
         .stroke = stroke_width{4.5},
         .dot = dot_radius{4},
         .selected_dot = selected_dot_radius{7}},
        {.name = "mark_ring_is_12_and_selecting_it_changes_nothing",
         .drawn_as = element_class::mark,
         .stroke = stroke_width{3},
         .dot = dot_radius{12},
         .selected_dot = selected_dot_radius{12}},
        {.name = "failed_is_no_stroke_or_dot",
         .drawn_as = element_class::failed,
         .stroke = stroke_width{0},
         .dot = dot_radius{0},
         .selected_dot = selected_dot_radius{0}},
    };
}

std::vector<dash_row> make_dash_rows()
{
    return {
        {.name = "of_25_points_are_two_dashes_and_a_cut_third",
         .line = {{{.x = 0, .y = 0}, {.x = 25, .y = 0}}},
         .expected = {{{{.x = 0, .y = 0}, {.x = 6, .y = 0}}},
                      {{{.x = 10, .y = 0}, {.x = 16, .y = 0}}},
                      {{{.x = 20, .y = 0}, {.x = 25, .y = 0}}}}},
        {.name = "begin_at_the_first_end",
         .line = {{{.x = 25, .y = 0}, {.x = 0, .y = 0}}},
         .expected = {{{{.x = 25, .y = 0}, {.x = 19, .y = 0}}},
                      {{{.x = 15, .y = 0}, {.x = 9, .y = 0}}},
                      {{{.x = 5, .y = 0}, {.x = 0, .y = 0}}}}},
        {.name = "along_a_slant_of_3_4_5_scaled_by_10",
         .line = {{{.x = 0, .y = 0}, {.x = 30, .y = 40}}},
         .expected = {{{{.x = 0, .y = 0}, {.x = 3.6, .y = 4.8}}},
                      {{{.x = 6, .y = 8}, {.x = 9.6, .y = 12.8}}},
                      {{{.x = 12, .y = 16}, {.x = 15.6, .y = 20.8}}},
                      {{{.x = 18, .y = 24}, {.x = 21.6, .y = 28.8}}},
                      {{{.x = 24, .y = 32}, {.x = 27.6, .y = 36.8}}}}},
        {.name = "of_4_points_are_one_short_dash",
         .line = {{{.x = 0, .y = 0}, {.x = 4, .y = 0}}},
         .expected = {{{{.x = 0, .y = 0}, {.x = 4, .y = 0}}}}},
        {.name = "of_10_points_are_one_dash_and_no_second",
         .line = {{{.x = 0, .y = 0}, {.x = 10, .y = 0}}},
         .expected = {{{{.x = 0, .y = 0}, {.x = 6, .y = 0}}}}},
        {.name = "of_10_and_a_half_points_end_in_a_dash_of_a_half",
         .line = {{{.x = 0, .y = 0}, {.x = 10.5, .y = 0}}},
         .expected = {{{{.x = 0, .y = 0}, {.x = 6, .y = 0}}}, {{{.x = 10, .y = 0}, {.x = 10.5, .y = 0}}}}},
        {.name = "of_no_length_are_none", .line = {{{.x = 3, .y = 3}, {.x = 3, .y = 3}}}, .expected = {}},
        {.name = "to_a_point_that_is_not_a_number_are_none",
         .line = {{{.x = 0, .y = 0}, {.x = not_a_number, .y = 0}}},
         .expected = {}},
        {.name = "to_a_point_at_infinity_are_none",
         .line = {{{.x = 0, .y = 0}, {.x = infinity, .y = 0}}},
         .expected = {}},
        {.name = "of_a_line_too_long_to_be_clipped_are_none",
         .line = {{{.x = 0, .y = 0}, {.x = 2e6, .y = 0}}},
         .expected = {}},
    };
}

std::vector<long_dash_row> make_long_dash_rows()
{
    return {
        {.name = "of_a_line_a_point_short_of_the_cap",
         .length = skeleton_solver_demo::longest_dashed_line - 1,
         .dashes = 100'000,
         .last_dash = {{{.x = 999'990, .y = 0}, {.x = 999'996, .y = 0}}}},
        {.name = "of_a_line_of_exactly_the_cap",
         .length = skeleton_solver_demo::longest_dashed_line,
         .dashes = 100'000,
         .last_dash = {{{.x = 999'990, .y = 0}, {.x = 999'996, .y = 0}}}},
        {.name = "of_a_line_a_point_over_the_cap_are_none",
         .length = skeleton_solver_demo::longest_dashed_line + 1,
         .dashes = 0,
         .last_dash = {}},
    };
}

std::vector<heading_row> make_heading_rows()
{
    return {
        {.name = "of_a_slant_of_3_4_5_is_a_unit_step",
         .line = {{{.x = 0, .y = 0}, {.x = 3, .y = 4}}},
         .expected =
             skeleton_solver_demo::segment_heading{
                 .step = skeleton_solver_demo::canvas_offset{skeleton_solver_demo::canvas_point{.x = 0.6, .y = 0.8}},
                 .length = skeleton_solver_demo::segment_length{5}}},
        {.name = "of_no_length_is_none", .line = {{{.x = 3, .y = 3}, {.x = 3, .y = 3}}}, .expected = std::nullopt},
        {.name = "to_a_point_that_is_not_a_number_is_none",
         .line = {{{.x = 0, .y = 0}, {.x = not_a_number, .y = 0}}},
         .expected = std::nullopt},
        {.name = "to_a_point_at_infinity_is_none",
         .line = {{{.x = 0, .y = 0}, {.x = infinity, .y = 0}}},
         .expected = std::nullopt},
        {.name = "to_a_point_at_infinity_on_both_axes_is_none",
         .line = {{{.x = 0, .y = 0}, {.x = infinity, .y = infinity}}},
         .expected = std::nullopt},
        {.name = "of_finite_ends_whose_squared_length_overflows_is_none",
         .line = {{{.x = 0, .y = 0}, {.x = 1e308, .y = 1e308}}},
         .expected = std::nullopt},
        {.name = "of_a_length_whose_square_is_subnormal_is_none",
         .line = {{{.x = 0, .y = 0}, {.x = 2e-162, .y = 0}}},
         .expected = std::nullopt},
        {.name = "of_a_great_length_whose_square_is_normal_is_a_unit_step",
         .line = {{{.x = 0, .y = 0}, {.x = 0x1p500, .y = 0}}},
         .expected =
             skeleton_solver_demo::segment_heading{
                 .step = skeleton_solver_demo::canvas_offset{skeleton_solver_demo::canvas_point{.x = 1, .y = 0}},
                 .length = skeleton_solver_demo::segment_length{0x1p500}}},
        {.name = "of_a_tiny_length_whose_square_is_normal_is_a_unit_step",
         .line = {{{.x = 0, .y = 0}, {.x = 0x1p-500, .y = 0}}},
         .expected =
             skeleton_solver_demo::segment_heading{
                 .step = skeleton_solver_demo::canvas_offset{skeleton_solver_demo::canvas_point{.x = 1, .y = 0}},
                 .length = skeleton_solver_demo::segment_length{0x1p-500}}},
    };
}
}
