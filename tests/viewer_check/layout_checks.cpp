#include "layout_checks.h"

#include "viewer_layout.h"

#include <array>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::detail::canvas_column_width;
using skeleton_solver_demo::detail::canvas_padding;
using skeleton_solver_demo::detail::column_widths;
using skeleton_solver_demo::detail::display_scale;
using skeleton_solver_demo::detail::pixel_length;
using skeleton_solver_demo::detail::point_length;
using skeleton_solver_demo::detail::side_column_width;
using skeleton_solver_demo::detail::usable_pixels;

struct scale_row
{
    std::string_view name;
    float reported;
    display_scale expected;
};

struct extent_row
{
    std::string_view name;
    point_length points;
    display_scale scale;
    usable_pixels usable;
    int expected;
};

struct column_row
{
    std::string_view name;
    pixel_length available;
    canvas_padding padding;
    display_scale scale;
    side_column_width expected_side;
    canvas_column_width expected_canvas;
};

inline constexpr float infinity = std::numeric_limits<float>::infinity();
inline constexpr float not_a_number = std::numeric_limits<float>::quiet_NaN();

inline constexpr std::array<scale_row, 5> scale_rows{{
    {.name = "a reported scale is used", .reported = 1.25F, .expected = display_scale{1.25F}},
    {.name = "zero is no scale", .reported = 0, .expected = display_scale{1}},
    {.name = "a negative scale is none", .reported = -2, .expected = display_scale{1}},
    {.name = "infinity is none", .reported = infinity, .expected = display_scale{1}},
    {.name = "not a number is none", .reported = not_a_number, .expected = display_scale{1}},
}};

inline constexpr std::array<extent_row, 8> extent_rows{{
    {.name = "points times the scale",
     .points = point_length{1000},
     .scale = display_scale{1.25F},
     .usable = usable_pixels{0},
     .expected = 1250},
    {.name = "the nearest pixel",
     .points = point_length{3},
     .scale = display_scale{0.5F},
     .usable = usable_pixels{0},
     .expected = 2},
    {.name = "within the usable bounds",
     .points = point_length{1000},
     .scale = display_scale{1},
     .usable = usable_pixels{1500},
     .expected = 1000},
    {.name = "as large as the usable bounds",
     .points = point_length{1000},
     .scale = display_scale{1},
     .usable = usable_pixels{1000},
     .expected = 1000},
    {.name = "no larger than the usable bounds",
     .points = point_length{1000},
     .scale = display_scale{1},
     .usable = usable_pixels{800},
     .expected = 800},
    {.name = "no bounds known",
     .points = point_length{1000},
     .scale = display_scale{1},
     .usable = usable_pixels{0},
     .expected = 1000},
    {.name = "negative bounds are none",
     .points = point_length{1000},
     .scale = display_scale{1},
     .usable = usable_pixels{-5},
     .expected = 1000},
    {.name = "no int can hold it",
     .points = point_length{1e30F},
     .scale = display_scale{1e30F},
     .usable = usable_pixels{0},
     .expected = (std::numeric_limits<int>::max)()},
}};

inline constexpr std::array<column_row, 10> column_rows{{
    {.name = "the canvas at its extent",
     .available = pixel_length{1440},
     .padding = canvas_padding{0},
     .scale = display_scale{1},
     .expected_side = side_column_width{300},
     .expected_canvas = canvas_column_width{840}},
    {.name = "sides narrow while the canvas keeps its extent",
     .available = pixel_length{1300},
     .padding = canvas_padding{0},
     .scale = display_scale{1},
     .expected_side = side_column_width{230},
     .expected_canvas = canvas_column_width{840}},
    {.name = "sides narrow no further than their least",
     .available = pixel_length{1200},
     .padding = canvas_padding{0},
     .scale = display_scale{1},
     .expected_side = side_column_width{200},
     .expected_canvas = canvas_column_width{800}},
    {.name = "the canvas gives up extent after the sides",
     .available = pixel_length{1000},
     .padding = canvas_padding{0},
     .scale = display_scale{1},
     .expected_side = side_column_width{200},
     .expected_canvas = canvas_column_width{600}},
    {.name = "sides stay at their widest",
     .available = pixel_length{2000},
     .padding = canvas_padding{0},
     .scale = display_scale{1},
     .expected_side = side_column_width{300},
     .expected_canvas = canvas_column_width{1400}},
    {.name = "the bounds scale with the display",
     .available = pixel_length{1000},
     .padding = canvas_padding{0},
     .scale = display_scale{2},
     .expected_side = side_column_width{400},
     .expected_canvas = canvas_column_width{200}},
    {.name = "the canvas column holds its padding beside the canvas",
     .available = pixel_length{1456},
     .padding = canvas_padding{16},
     .scale = display_scale{1},
     .expected_side = side_column_width{300},
     .expected_canvas = canvas_column_width{856}},
    {.name = "a pixel of canvas between the sides at their least",
     .available = pixel_length{401},
     .padding = canvas_padding{0},
     .scale = display_scale{1},
     .expected_side = side_column_width{200},
     .expected_canvas = canvas_column_width{1}},
    {.name = "the sides give up extent once the canvas has none",
     .available = pixel_length{301},
     .padding = canvas_padding{0},
     .scale = display_scale{1},
     .expected_side = side_column_width{150},
     .expected_canvas = canvas_column_width{1}},
    {.name = "no column is under a pixel wide",
     .available = pixel_length{0},
     .padding = canvas_padding{0},
     .scale = display_scale{1},
     .expected_side = side_column_width{1},
     .expected_canvas = canvas_column_width{1}},
}};

[[nodiscard]] source_failure make_row_failure(std::string_view row, std::string_view what);
[[nodiscard]] std::optional<source_failure> find_failed_scale_row();
[[nodiscard]] std::optional<source_failure> find_failed_extent_row();
[[nodiscard]] std::optional<source_failure> find_failed_column_row();

source_failure make_row_failure(std::string_view row, std::string_view what)
{
    return source_failure{.message = "layout row \"" + std::string{row} + "\": " + std::string{what}};
}

std::optional<source_failure> find_failed_scale_row()
{
    for (scale_row const& row : scale_rows)
    {
        display_scale const got = skeleton_solver_demo::detail::get_usable_scale(row.reported);
        if (got.value != row.expected.value)
        {
            return make_row_failure(row.name, "scale " + std::to_string(got.value));
        }
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_extent_row()
{
    for (extent_row const& row : extent_rows)
    {
        int const got = skeleton_solver_demo::detail::get_window_extent(row.points, row.scale, row.usable);
        if (got != row.expected)
        {
            return make_row_failure(row.name, "extent " + std::to_string(got));
        }
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_column_row()
{
    for (column_row const& row : column_rows)
    {
        column_widths const got = skeleton_solver_demo::detail::split_columns(row.available, row.padding, row.scale);
        bool const is_split_as_stated =
            got.side.value == row.expected_side.value && got.canvas.value == row.expected_canvas.value;
        if (!is_split_as_stated)
        {
            return make_row_failure(row.name, "sides " + std::to_string(got.side.value) + ", canvas "
                                                  + std::to_string(got.canvas.value));
        }
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_layout_row()
{
    if (std::optional<source_failure> failed = find_failed_scale_row())
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_failed_extent_row())
    {
        return failed;
    }
    return find_failed_column_row();
}
}
