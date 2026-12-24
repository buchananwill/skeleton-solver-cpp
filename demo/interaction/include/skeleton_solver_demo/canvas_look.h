#pragma once

#include <skeleton_solver/strong_value.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_colour.h>
#include <vector>

namespace skeleton_solver_demo
{
enum class element_class;
enum class emphasis;

using stroke_width = skeleton_solver::strong_value<struct stroke_width_tag, double>;
using dot_radius = skeleton_solver::strong_value<struct dot_radius_tag, double>;
using halo_margin = skeleton_solver::strong_value<struct halo_margin_tag, double>;
using label_size = skeleton_solver::strong_value<struct label_size_tag, double>;
using segment_length = skeleton_solver::strong_value<struct segment_length_tag, double>;

struct segment_heading
{
    canvas_offset step; // of length 1, from the first end towards the second
    segment_length length;
};

inline constexpr element_colour selection_colour{0x40c057};
inline constexpr halo_margin selection_margin{3}; // beyond the element on every side
inline constexpr label_size label_font_size{12};
inline constexpr stroke_width mark_ring_width{2}; // the mark's ring has the radius get_dot_radius gives
inline constexpr double longest_dashed_line = 1'000'000;

// Sizes are in points. A class with no stroke, or no dot, has the size 0, as `failed` has both.
[[nodiscard]] stroke_width get_stroke_width(element_class drawn_as);
[[nodiscard]] dot_radius get_dot_radius(element_class drawn_as, emphasis drawn_with);
// Nothing where the square of the length is no normal double, as its step could not have length 1: a segment with no
// length or an end not finite, and an axis past about 1.3e154 or every axis under about 1.5e-154.
[[nodiscard]] std::optional<segment_heading> find_heading(canvas_segment ends);
// The dashes of a line already clipped to the canvas: 6 points drawn and 4 skipped from the first end, the last dash
// cut at the second. A line with no heading or longer than longest_dashed_line points gives none, a refusal and not a
// line without dashes.
[[nodiscard]] std::vector<canvas_segment> make_dashes(canvas_segment clipped);
}
