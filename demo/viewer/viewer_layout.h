#pragma once

#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <string_view>

namespace skeleton_solver_demo::detail
{
using point_length = skeleton_solver::strong_value<struct point_length_tag, float>;
using pixel_length = skeleton_solver::strong_value<struct pixel_length_tag, float>;
using display_scale = skeleton_solver::strong_value<struct display_scale_tag, float>;
using usable_pixels = skeleton_solver::strong_value<struct usable_pixels_tag, int>;
using side_column_width = skeleton_solver::strong_value<struct side_column_width_tag, float>;
using canvas_column_width = skeleton_solver::strong_value<struct canvas_column_width_tag, float>;
// Of both sides of the canvas's column together, in pixels.
using canvas_padding = skeleton_solver::strong_value<struct canvas_padding_tag, float>;

inline constexpr std::string_view viewer_title = "skeleton viewer"; // the window's title and its Dear ImGui window's id

// Canvas points (viewer 25 and 34), which the display's scale turns into the pixels of the window and its columns.
inline constexpr point_length canvas_extent{840};
inline constexpr point_length widest_side_column{300};
inline constexpr point_length narrowest_side_column{200};

// Guesses: the spec gives no figure for these, and none is measured.
inline constexpr point_length guessed_below_canvas_height{80};
inline constexpr point_length guessed_margin_width{40};
inline constexpr point_length guessed_margin_height{40};
inline constexpr float guessed_case_list_rows = 12;
inline constexpr std::size_t guessed_field_capacity = 1024; // the characters a field takes, its terminator included

inline constexpr point_length opening_width{(2 * widest_side_column.value) + canvas_extent.value
                                            + guessed_margin_width.value};
inline constexpr point_length opening_height{canvas_extent.value + guessed_below_canvas_height.value
                                             + guessed_margin_height.value};

struct column_widths
{
    side_column_width side;
    canvas_column_width canvas;
};

[[nodiscard]] display_scale get_usable_scale(float reported);
[[nodiscard]] int get_window_extent(point_length points, display_scale scale, usable_pixels usable);
// The canvas column's width holds its padding beside the canvas. Where the window cannot hold both side columns at
// their least, they give up extent too, and no column is under a pixel wide.
[[nodiscard]] column_widths split_columns(pixel_length available, canvas_padding padding, display_scale scale);
}
