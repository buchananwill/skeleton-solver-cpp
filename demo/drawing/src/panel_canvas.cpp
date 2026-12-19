#include "panel_canvas.h"

#include "markup.h"
#include "panel_units.h"

#include <array>
#include <optional>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/panel_view.h>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] bool is_outside_panel(panel_point point);
[[nodiscard]] markup_point to_markup(panel_point point);
[[nodiscard]] circle_radius get_radius(element_class drawn_as, panel_size size);

inline constexpr int large_dot_radius = 60;
inline constexpr int step_dot_radius = 110;
inline constexpr int large_ring_radius = 220;
inline constexpr int step_ring_radius = 400;

void draw_line(panel_canvas& canvas, element_class drawn_as, std::array<std::optional<panel_point>, 2> ends)
{
    auto const [from, to] = ends;
    bool const has_undrawable_end = !from || !to;
    if (has_undrawable_end)
    {
        count_not_drawn(canvas);
        return;
    }
    bool const has_end_outside = is_outside_panel(*from) || is_outside_panel(*to);
    if (has_end_outside)
    {
        ++canvas.drawing.outside.value;
    }
    append_line(canvas.drawing.elements, drawn_as, {to_markup(*from), to_markup(*to)});
}

void draw_dot_or_ring(panel_canvas& canvas, element_class drawn_as, std::optional<panel_point> centre)
{
    if (!centre)
    {
        count_not_drawn(canvas);
        return;
    }
    if (is_outside_panel(*centre))
    {
        ++canvas.drawing.outside.value;
    }
    append_circle(canvas.drawing.elements, drawn_as, to_markup(*centre), get_radius(drawn_as, canvas.drawing.size));
}

void draw_failed_ground(panel_canvas& canvas)
{
    open_element(canvas.drawing.elements, element_shape::rect, element_class::failed);
    append_box(canvas.drawing.elements, markup_point{.x = 0, .y = 0}, make_square(units_across_panel));
    canvas.drawing.elements += "/>\n";
}

void count_not_drawn(panel_canvas& canvas)
{
    ++canvas.drawing.not_drawn.value;
}

bool is_outside_panel(panel_point point)
{
    return point.x < 0 || point.x > units_across_panel || point.y < 0 || point.y > units_across_panel;
}

markup_point to_markup(panel_point point)
{
    return markup_point{.x = point.x, .y = point.y};
}

circle_radius get_radius(element_class drawn_as, panel_size size)
{
    bool const is_large = size == panel_size::large;
    if (drawn_as == element_class::mark)
    {
        return circle_radius{is_large ? large_ring_radius : step_ring_radius};
    }
    return circle_radius{is_large ? large_dot_radius : step_dot_radius};
}
}
