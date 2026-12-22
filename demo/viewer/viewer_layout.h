#pragma once

namespace skeleton_solver_demo::detail
{
// Canvas points (viewer 25 and 34), which the display's scale turns into the pixels of the window and its columns.
inline constexpr float canvas_extent = 840;
inline constexpr float widest_side_column = 300;
inline constexpr float narrowest_side_column = 200;
inline constexpr float below_canvas_height = 80;
inline constexpr float frame_allowance = 40;

inline constexpr float opening_width = (2 * widest_side_column) + canvas_extent + frame_allowance;
inline constexpr float opening_height = canvas_extent + below_canvas_height + frame_allowance;
}
