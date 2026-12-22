#pragma once

#include <skeleton_solver/strong_value.h>

#include <array>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <vector>

namespace skeleton_solver_demo
{
using stroke_width = skeleton_solver::strong_value<struct stroke_width_tag, double>;
using dot_radius = skeleton_solver::strong_value<struct dot_radius_tag, double>;
using halo_margin = skeleton_solver::strong_value<struct halo_margin_tag, double>;
using label_size = skeleton_solver::strong_value<struct label_size_tag, double>;

inline constexpr element_colour selection_colour{0x40c057};
inline constexpr halo_margin selection_margin{3}; // beyond the element on every side
inline constexpr label_size label_font_size{12};
inline constexpr stroke_width mark_ring_width{2}; // the mark's ring has the radius get_dot_radius gives

// Sizes are in points. A class with no stroke, or no dot, has the size 0, as `failed` has both.
[[nodiscard]] stroke_width get_stroke_width(element_class drawn_as);
[[nodiscard]] dot_radius get_dot_radius(element_class drawn_as, emphasis drawn_with);
// The dashes of a line already clipped to the canvas: 6 points drawn and 4 skipped from the first end, the last dash
// cut at the second. A line that is empty, not finite or longer than a million points gives none.
[[nodiscard]] std::vector<std::array<canvas_point, 2>> make_dashes(std::array<canvas_point, 2> clipped);
}
