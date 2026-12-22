#include "paint_checks.h"

#include "canvas_mapping.h"
#include "frame_image.h"
#include "style_scale.h"
#include "viewer_state.h"

#include <skeleton_solver/strong_value.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::canvas_drawing;
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::canvas_segment;
using skeleton_solver_demo::element_colour;
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::viewer_state;

// A point of the frame in its pixels, pixel (i, j) being centred on (i + 0.5, j + 0.5).
using pixel_point = skeleton_solver::strong_value<struct pixel_point_tag, canvas_point>;

// Canvas points that a pixel's centre keeps from a stroke's edge or a dot's to be the fill's alone.
inline constexpr double paint_clearance = 2;
inline constexpr int span_end_pixels = 2;

[[nodiscard]] std::optional<canvas_drawing> compose_shown(viewer_state const& state);
[[nodiscard]] pixel_point get_pixel_point(viewer_state const& state, canvas_point point);
[[nodiscard]] canvas_point get_point_of_pixel(viewer_state const& state, pixel_point pixel);
[[nodiscard]] std::optional<element_colour> get_pixel_colour(frame_image const& image, pixel_point pixel);
[[nodiscard]] double get_distance(canvas_segment ends, canvas_point at);
[[nodiscard]] bool is_painted_over(canvas_drawing const& drawing, canvas_point at);
// The centres of the span's row of pixels that the fill alone paints.
void append_clear_pixels(viewer_state const& state, canvas_drawing const& drawing, skeleton_solver_demo::fill_span span,
                         std::vector<pixel_point>& clear);

pixel_density get_pixel_density()
{
    auto const scale = static_cast<double>(skeleton_solver_demo::detail::get_style_scale().value);
    ImVec2 const per_unit = ImGui::GetIO().DisplayFramebufferScale;
    return pixel_density{
        canvas_point{.x = scale * static_cast<double>(per_unit.x), .y = scale * static_cast<double>(per_unit.y)}};
}

std::optional<source_failure> find_faded_fill(frame_image const& image, viewer_state const& state)
{
    std::optional<canvas_drawing> const drawing = compose_shown(state);
    if (!drawing)
    {
        return source_failure{.message = "the frame's canvas has no camera"};
    }
    std::vector<pixel_point> clear;
    for (skeleton_solver_demo::fill_span const& span : drawing->fill)
    {
        append_clear_pixels(state, *drawing, span, clear);
    }
    if (clear.empty())
    {
        return source_failure{.message = "no pixel of a fill span is clear of the strokes and dots"};
    }
    element_colour const region = skeleton_solver_demo::get_region_colour(drawing->ground);
    auto const faded = std::ranges::find_if(clear, [&image, region](pixel_point centre) {
        std::optional<element_colour> const found = get_pixel_colour(image, centre);
        return !found || found->value != region.value;
    });
    if (faded == clear.end())
    {
        return std::nullopt;
    }
    return source_failure{.message = "the fill is not the region's colour at pixel (" + std::to_string(faded->value.x)
                                     + ", " + std::to_string(faded->value.y) + ")"};
}

std::optional<canvas_drawing> compose_shown(viewer_state const& state)
{
    std::optional<skeleton_solver_demo::canvas_view> const view = skeleton_solver_demo::detail::get_canvas_view(state);
    if (!view)
    {
        return std::nullopt;
    }
    return skeleton_solver_demo::compose_canvas(state.current, *view, state.labels);
}

pixel_point get_pixel_point(viewer_state const& state, canvas_point point)
{
    canvas_point const density = get_pixel_density().value;
    canvas_point const corner = state.origin.value;
    return pixel_point{canvas_point{.x = (corner.x + point.x) * density.x, .y = (corner.y + point.y) * density.y}};
}

canvas_point get_point_of_pixel(viewer_state const& state, pixel_point pixel)
{
    canvas_point const density = get_pixel_density().value;
    canvas_point const corner = state.origin.value;
    return canvas_point{.x = (pixel.value.x / density.x) - corner.x, .y = (pixel.value.y / density.y) - corner.y};
}

// Nothing off the frame.
std::optional<element_colour> get_pixel_colour(frame_image const& image, pixel_point pixel)
{
    double const column = std::floor(pixel.value.x);
    double const row = std::floor(pixel.value.y);
    bool const is_on_row = column >= 0 && column < image.width && row >= 0;
    if (!is_on_row)
    {
        return std::nullopt;
    }
    std::size_t const at =
        (static_cast<std::size_t>(row) * static_cast<std::size_t>(image.width)) + static_cast<std::size_t>(column);
    if (at >= image.pixels.size())
    {
        return std::nullopt;
    }
    return element_colour{image.pixels[at] & 0x00ffffffU};
}

double get_distance(canvas_segment ends, canvas_point at)
{
    auto const [from, to] = ends;
    double const across = to.x - from.x;
    double const down = to.y - from.y;
    double const squared = (across * across) + (down * down);
    double const along = ((at.x - from.x) * across) + ((at.y - from.y) * down);
    double const share = squared > 0 ? std::clamp(along / squared, 0.0, 1.0) : 0.0;
    double const aside = at.x - (from.x + (share * across));
    double const below = at.y - (from.y + (share * down));
    return std::sqrt((aside * aside) + (below * below));
}

bool is_painted_over(canvas_drawing const& drawing, canvas_point at)
{
    bool const is_on_stroke =
        std::ranges::any_of(drawing.strokes, [at](skeleton_solver_demo::canvas_stroke const& stroke) {
            double const half = skeleton_solver_demo::get_stroke_width(stroke.drawn_as).value / 2;
            return get_distance(stroke.ends, at) < half + paint_clearance;
        });
    bool const is_on_dot = std::ranges::any_of(drawing.dots, [at](skeleton_solver_demo::canvas_dot const& dot) {
        double const reach = skeleton_solver_demo::get_dot_radius(dot.drawn_as, dot.emphasis).value
                             + skeleton_solver_demo::mark_ring_width.value;
        return get_distance({dot.centre, dot.centre}, at) < reach + paint_clearance;
    });
    return is_on_stroke || is_on_dot;
}

void append_clear_pixels(viewer_state const& state, canvas_drawing const& drawing, skeleton_solver_demo::fill_span span,
                         std::vector<pixel_point>& clear)
{
    double const row = span.row.value + 0.5;
    pixel_point const left = get_pixel_point(state, {.x = span.left.value, .y = row});
    pixel_point const right = get_pixel_point(state, {.x = span.right.value, .y = row});
    auto const first = static_cast<int>(std::ceil(left.value.x)) + span_end_pixels;
    auto const after = static_cast<int>(std::floor(right.value.x)) - span_end_pixels;
    for (int column = first; column < after; ++column)
    {
        pixel_point const centre{canvas_point{.x = column + 0.5, .y = std::floor(left.value.y) + 0.5}};
        if (!is_painted_over(drawing, get_point_of_pixel(state, centre)))
        {
            clear.push_back(centre);
        }
    }
}
}
