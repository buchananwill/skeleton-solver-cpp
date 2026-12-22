#include "canvas_parts.h"
#include "colour_channels.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <cmath>
#include <imgui.h>
#include <limits>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/page_colour.h>

namespace skeleton_solver_demo::detail
{
struct paint_frame // where the canvas stands in Dear ImGui's window, and its units to a point
{
    screen_origin origin;
    display_scale scale;
};

[[nodiscard]] ImVec2 get_window_point(paint_frame frame, canvas_point point);
[[nodiscard]] ImU32 make_paint(element_colour colour, emphasis drawn_with);
void paint_ground(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame, canvas_size size);
void paint_fill(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame);
void paint_halos(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame);
void paint_stroke_halo(ImDrawList& list, canvas_stroke stroke, paint_frame frame);
void paint_dot_halo(ImDrawList& list, canvas_dot dot, paint_frame frame);
void paint_stroke(ImDrawList& list, canvas_stroke stroke, paint_frame frame);
void paint_dot(ImDrawList& list, canvas_dot dot, paint_frame frame);
void paint_elements(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame);
void paint_labels(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame);

// Canvas 12's order: ground, fill, halos, input edges, graph edges, dots, marks, labels.
void paint_canvas(canvas_drawing const& drawing, screen_origin origin, canvas_size size, display_scale scale)
{
    paint_frame const frame{.origin = origin, .scale = scale};
    ImDrawList& list = *ImGui::GetWindowDrawList();
    canvas_point const far_corner{.x = size.width.value, .y = size.height.value};
    list.PushClipRect(get_window_point(frame, canvas_point{}), get_window_point(frame, far_corner), true);
    paint_ground(list, drawing, frame, size);
    paint_fill(list, drawing, frame);
    paint_halos(list, drawing, frame);
    paint_elements(list, drawing, frame);
    paint_labels(list, drawing, frame);
    list.PopClipRect();
}

ImVec2 get_window_point(paint_frame frame, canvas_point point)
{
    double const scale = frame.scale.value;
    return ImVec2{static_cast<float>((frame.origin.value.x + point.x) * scale),
                  static_cast<float>((frame.origin.value.y + point.y) * scale)};
}

ImU32 make_paint(element_colour colour, emphasis drawn_with)
{
    double const opacity = drawn_with == emphasis::dimmed ? dimmed_opacity.value : 1;
    return ImU32{
        ImColor{get_red(colour), get_green(colour), get_blue(colour), static_cast<int>(std::lround(opacity * 255))}};
}

// The canvas's own ground, never Dear ImGui's style (canvas 7).
void paint_ground(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame, canvas_size size)
{
    element_colour const ground =
        drawing.ground == region_ground::failed ? get_colour(element_class::failed) : background_colour;
    list.AddRectFilled(get_window_point(frame, canvas_point{}),
                       get_window_point(frame, canvas_point{.x = size.width.value, .y = size.height.value}),
                       make_paint(ground, emphasis::none));
}

void paint_fill(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame)
{
    ImU32 const colour = make_paint(get_region_colour(drawing.ground), emphasis::none);
    for (fill_span const& span : drawing.fill)
    {
        double const row = span.row.value;
        list.AddRectFilled(get_window_point(frame, canvas_point{.x = span.left.value, .y = row}),
                           get_window_point(frame, canvas_point{.x = span.right.value, .y = row + 1}), colour);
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
    for (canvas_dot const& dot : drawing.dots)
    {
        if (dot.emphasis == emphasis::selected)
        {
            paint_dot_halo(list, dot, frame);
        }
    }
}

void paint_stroke_halo(ImDrawList& list, canvas_stroke stroke, paint_frame frame)
{
    double const width = get_stroke_width(stroke.drawn_as).value + (2 * selection_margin.value);
    list.AddLine(get_window_point(frame, stroke.ends[0]), get_window_point(frame, stroke.ends[1]),
                 make_paint(selection_colour, emphasis::none), static_cast<float>(width) * frame.scale.value);
}

void paint_dot_halo(ImDrawList& list, canvas_dot dot, paint_frame frame)
{
    ImVec2 const centre = get_window_point(frame, dot.centre);
    ImU32 const colour = make_paint(selection_colour, emphasis::none);
    double const radius = get_dot_radius(dot.drawn_as, dot.emphasis).value;
    if (dot.drawn_as == element_class::mark)
    {
        double const width = mark_ring_width.value + (2 * selection_margin.value);
        list.AddCircle(centre, static_cast<float>(radius) * frame.scale.value, colour, 0,
                       static_cast<float>(width) * frame.scale.value);
        return;
    }
    list.AddCircleFilled(centre, static_cast<float>(radius + selection_margin.value) * frame.scale.value, colour);
}

void paint_stroke(ImDrawList& list, canvas_stroke stroke, paint_frame frame)
{
    ImU32 const colour = make_paint(get_colour(stroke.drawn_as), stroke.emphasis);
    float const width = static_cast<float>(get_stroke_width(stroke.drawn_as).value) * frame.scale.value;
    if (stroke.drawn_as != element_class::culled)
    {
        list.AddLine(get_window_point(frame, stroke.ends[0]), get_window_point(frame, stroke.ends[1]), colour, width);
        return;
    }
    for (canvas_segment const& dash : make_dashes(stroke.ends))
    {
        list.AddLine(get_window_point(frame, dash[0]), get_window_point(frame, dash[1]), colour, width);
    }
}

// A mark is a ring and every other dot is filled (canvas 8).
void paint_dot(ImDrawList& list, canvas_dot dot, paint_frame frame)
{
    ImVec2 const centre = get_window_point(frame, dot.centre);
    ImU32 const colour = make_paint(get_colour(dot.drawn_as), dot.emphasis);
    float const radius = static_cast<float>(get_dot_radius(dot.drawn_as, dot.emphasis).value) * frame.scale.value;
    if (dot.drawn_as == element_class::mark)
    {
        list.AddCircle(centre, radius, colour, 0, static_cast<float>(mark_ring_width.value) * frame.scale.value);
        return;
    }
    list.AddCircleFilled(centre, radius, colour);
}

void paint_elements(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame)
{
    for (canvas_stroke const& stroke : drawing.strokes)
    {
        if (stroke.drawn_as != element_class::mark)
        {
            paint_stroke(list, stroke, frame);
        }
    }
    for (canvas_dot const& dot : drawing.dots)
    {
        if (dot.drawn_as != element_class::mark)
        {
            paint_dot(list, dot, frame);
        }
    }
    for (canvas_stroke const& stroke : drawing.strokes)
    {
        if (stroke.drawn_as == element_class::mark)
        {
            paint_stroke(list, stroke, frame);
        }
    }
    for (canvas_dot const& dot : drawing.dots)
    {
        if (dot.drawn_as == element_class::mark)
        {
            paint_dot(list, dot, frame);
        }
    }
}

// An id stands with its bottom left at the label's point, and a removed vertex's x is centred on it (canvas 15 and 16).
void paint_labels(ImDrawList& list, canvas_drawing const& drawing, paint_frame frame)
{
    float const size = static_cast<float>(label_font_size.value) * frame.scale.value;
    ImU32 const colour = make_paint(ink_colour, emphasis::none);
    for (canvas_label const& label : drawing.labels)
    {
        ImVec2 const extent =
            ImGui::GetFont()->CalcTextSizeA(size, (std::numeric_limits<float>::max)(), 0.0F, label.text.c_str());
        ImVec2 const at = get_window_point(frame, label.at);
        ImVec2 const corner = label.kind == label_kind::removed ? ImVec2{at.x - (extent.x / 2), at.y - (extent.y / 2)}
                                                                : ImVec2{at.x, at.y - extent.y};
        list.AddText(ImGui::GetFont(), size, corner, colour, label.text.c_str());
    }
}
}
