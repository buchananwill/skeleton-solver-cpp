#include "canvas_paint.h"

#include "canvas_mapping.h"
#include "colour_channels.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <imgui.h>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/page_colour.h>

namespace skeleton_solver_demo::detail
{
struct paint_frame // where the canvas stands in Dear ImGui's window, its units to a point and its extent
{
    screen_origin origin;
    display_scale scale;
    canvas_point far_corner;
};

struct line_paint
{
    ImU32 colour;
    stroke_width width;
};

struct dot_paint
{
    ImU32 colour;
    halo_margin margin; // beyond the dot on every side
};

enum class canvas_layer { elements, marks };

[[nodiscard]] ImVec2 get_window_point(paint_frame frame, canvas_point point);
[[nodiscard]] ImVec2 get_pixel_corner(paint_frame frame, canvas_point point);
// The vector of this length from the segment's first end towards its second, or nothing where it has no length.
[[nodiscard]] std::optional<canvas_offset> find_along(canvas_segment ends, double length);
// The segment reaching this far beyond each of its ends.
[[nodiscard]] canvas_segment extend_ends(canvas_segment ends, halo_margin margin);
void paint_line(ImDrawList& list, canvas_segment ends, paint_frame frame, line_paint paint);
[[nodiscard]] ImU32 make_paint(element_colour colour, emphasis drawn_with);
[[nodiscard]] canvas_layer get_layer(element_class drawn_as);
[[nodiscard]] bool reaches_canvas(paint_frame frame, canvas_point centre, double reach);
void paint_ground(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame);
void paint_fill(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame);
void paint_halos(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame);
void paint_stroke_halo(ImDrawList& list, canvas_stroke stroke, paint_frame frame);
void paint_stroke(ImDrawList& list, canvas_stroke stroke, paint_frame frame);
void paint_dot(ImDrawList& list, canvas_dot dot, paint_frame frame, dot_paint paint);
void paint_layer(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame, canvas_layer layer);
void paint_labels(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame);

// Canvas 12's order: ground, fill, halos, input edges, graph edges, dots, marks, labels.
void paint_canvas(canvas_drawing const& drawing, screen_origin origin, canvas_size size, display_scale scale)
{
    paint_frame const frame{
        .origin = origin, .scale = scale, .far_corner = canvas_point{.x = size.width.value, .y = size.height.value}};
    ImDrawList& list = *ImGui::GetWindowDrawList();
    list.PushClipRect(get_window_point(frame, canvas_point{}), get_window_point(frame, frame.far_corner), true);
    paint_ground(list, drawing, frame);
    paint_fill(list, drawing, frame);
    paint_halos(list, drawing, frame);
    // compose_canvas gives input edges before graph edges, so only the marks are held back.
    paint_layer(list, drawing, frame, canvas_layer::elements);
    paint_layer(list, drawing, frame, canvas_layer::marks);
    paint_labels(list, drawing, frame);
    list.PopClipRect();
}

ImVec2 get_window_point(paint_frame frame, canvas_point point)
{
    window_position const at = get_window_position(point, frame.origin, frame.scale);
    return ImVec2{static_cast<float>(at.x), static_cast<float>(at.y)};
}

// The corner between pixels that fills those whose centres a rectangle from the point would.
ImVec2 get_pixel_corner(paint_frame frame, canvas_point point)
{
    ImVec2 const at = get_window_point(frame, point);
    return ImVec2{std::ceil(at.x - 0.5F), std::ceil(at.y - 0.5F)};
}

// A filled quadrilateral and not AddLine, whose anti-aliasing is a texture that the software renderer samples at its
// nearest texel, so that a diagonal line can come out one pixel wide.
void paint_line(ImDrawList& list, canvas_segment ends, paint_frame frame, line_paint paint)
{
    auto const [from, to] = ends;
    std::optional<canvas_offset> const half = find_along(ends, paint.width.value / 2);
    if (!half)
    {
        return;
    }
    canvas_point const aside{.x = -half->value.y, .y = half->value.x};
    // Clockwise on the screen, which Dear ImGui's anti-aliased fill takes to lie outside each side.
    std::array<ImVec2, 4> const corners{
        get_window_point(frame, canvas_point{.x = from.x - aside.x, .y = from.y - aside.y}),
        get_window_point(frame, canvas_point{.x = to.x - aside.x, .y = to.y - aside.y}),
        get_window_point(frame, canvas_point{.x = to.x + aside.x, .y = to.y + aside.y}),
        get_window_point(frame, canvas_point{.x = from.x + aside.x, .y = from.y + aside.y})};
    list.AddConvexPolyFilled(corners.data(), static_cast<int>(corners.size()), paint.colour);
}

std::optional<canvas_offset> find_along(canvas_segment ends, double length)
{
    auto const [from, to] = ends;
    double const across = to.x - from.x;
    double const down = to.y - from.y;
    double const span = std::sqrt((across * across) + (down * down));
    bool const has_length = span > 0;
    if (!has_length)
    {
        return std::nullopt;
    }
    double const share = length / span;
    return canvas_offset{canvas_point{.x = across * share, .y = down * share}};
}

canvas_segment extend_ends(canvas_segment ends, halo_margin margin)
{
    std::optional<canvas_offset> const beyond = find_along(ends, margin.value);
    if (!beyond)
    {
        return ends;
    }
    auto const [from, to] = ends;
    return canvas_segment{canvas_point{.x = from.x - beyond->value.x, .y = from.y - beyond->value.y},
                          canvas_point{.x = to.x + beyond->value.x, .y = to.y + beyond->value.y}};
}

ImU32 make_paint(element_colour colour, emphasis drawn_with)
{
    double const opacity = drawn_with == emphasis::dimmed ? dimmed_opacity.value : 1;
    return ImU32{
        ImColor{get_red(colour), get_green(colour), get_blue(colour), static_cast<int>(std::lround(opacity * 255))}};
}

canvas_layer get_layer(element_class drawn_as)
{
    return drawn_as == element_class::mark ? canvas_layer::marks : canvas_layer::elements;
}

// What lies off the canvas never reaches the window, whose floats cannot hold every double (demo 44).
bool reaches_canvas(paint_frame frame, canvas_point centre, double reach)
{
    bool const is_across = centre.x >= -reach && centre.x <= frame.far_corner.x + reach;
    bool const is_down = centre.y >= -reach && centre.y <= frame.far_corner.y + reach;
    return is_across && is_down;
}

// The canvas's own ground, never Dear ImGui's style (canvas 7).
void paint_ground(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame)
{
    element_colour const ground =
        drawing.ground == region_ground::failed ? get_colour(element_class::failed) : background_colour;
    list.AddRectFilled(get_window_point(frame, canvas_point{}), get_window_point(frame, frame.far_corner),
                       make_paint(ground, emphasis::none));
}

void paint_fill(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame)
{
    ImU32 const colour = make_paint(get_region_colour(drawing.ground), emphasis::none);
    // On whole pixels and without anti-aliasing, which would fade each one-point row that ends between two pixels.
    for (fill_span const& span : drawing.fill)
    {
        double const row = span.row.value;
        list.PrimReserve(6, 4);
        list.PrimRect(get_pixel_corner(frame, canvas_point{.x = span.left.value, .y = row}),
                      get_pixel_corner(frame, canvas_point{.x = span.right.value, .y = row + 1}), colour);
    }
}

void paint_halos(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame)
{
    for (canvas_stroke const& stroke : drawing.strokes)
    {
        if (stroke.emphasis == emphasis::selected)
        {
            paint_stroke_halo(list, stroke, frame);
        }
    }
    dot_paint const halo{.colour = make_paint(selection_colour, emphasis::none), .margin = selection_margin};
    for (canvas_dot const& dot : drawing.dots)
    {
        if (dot.emphasis == emphasis::selected)
        {
            paint_dot(list, dot, frame, halo);
        }
    }
}

void paint_stroke_halo(ImDrawList& list, canvas_stroke stroke, paint_frame frame)
{
    stroke_width const width{get_stroke_width(stroke.drawn_as).value + (2 * selection_margin.value)};
    paint_line(list, extend_ends(stroke.ends, selection_margin), frame,
               {.colour = make_paint(selection_colour, emphasis::none), .width = width});
}

void paint_stroke(ImDrawList& list, canvas_stroke stroke, paint_frame frame)
{
    line_paint const paint{.colour = make_paint(get_colour(stroke.drawn_as), stroke.emphasis),
                           .width = get_stroke_width(stroke.drawn_as)};
    if (stroke.drawn_as != element_class::culled)
    {
        paint_line(list, stroke.ends, frame, paint);
        return;
    }
    for (canvas_segment const& dash : make_dashes(stroke.ends))
    {
        paint_line(list, dash, frame, paint);
    }
}

void paint_dot(ImDrawList& list, canvas_dot dot, paint_frame frame, dot_paint paint)
{
    double const radius = get_dot_radius(dot.drawn_as, dot.emphasis).value;
    double const margin = paint.margin.value;
    if (!reaches_canvas(frame, dot.centre, radius + mark_ring_width.value + margin))
    {
        return;
    }
    ImVec2 const centre = get_window_point(frame, dot.centre);
    if (dot.drawn_as == element_class::mark)
    {
        list.AddCircle(centre, get_window_length(radius, frame.scale), paint.colour, 0,
                       get_window_length(mark_ring_width.value + (2 * margin), frame.scale));
        return;
    }
    list.AddCircleFilled(centre, get_window_length(radius + margin, frame.scale), paint.colour);
}

void paint_layer(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame, canvas_layer layer)
{
    for (canvas_stroke const& stroke : drawing.strokes)
    {
        if (get_layer(stroke.drawn_as) == layer)
        {
            paint_stroke(list, stroke, frame);
        }
    }
    for (canvas_dot const& dot : drawing.dots)
    {
        if (get_layer(dot.drawn_as) == layer)
        {
            paint_dot(list, dot, frame,
                      {.colour = make_paint(get_colour(dot.drawn_as), dot.emphasis), .margin = halo_margin{0}});
        }
    }
}

// A removed vertex's x is centred on the label's point, and any other label stands with its bottom left there (canvas
// 15 and 16).
void paint_labels(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame)
{
    float const size = get_window_length(label_font_size.value, frame.scale);
    ImU32 const colour = make_paint(ink_colour, emphasis::none);
    for (canvas_label const& label : drawing.labels)
    {
        ImVec2 const extent =
            ImGui::GetFont()->CalcTextSizeA(size, (std::numeric_limits<float>::max)(), 0.0F, label.text.c_str());
        if (!reaches_canvas(frame, label.at,
                            get_points(static_cast<double>((std::max)(extent.x, extent.y)), frame.scale)))
        {
            continue;
        }
        ImVec2 const at = get_window_point(frame, label.at);
        ImVec2 const corner = label.kind == label_kind::removed ? ImVec2{at.x - (extent.x / 2), at.y - (extent.y / 2)}
                                                                : ImVec2{at.x, at.y - extent.y};
        list.AddText(ImGui::GetFont(), size, corner, colour, label.text.c_str());
    }
}
}
