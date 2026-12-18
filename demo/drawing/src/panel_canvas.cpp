#include "panel_canvas.h"

#include "element_class.h"
#include "number_text.h"
#include "panel_units.h"
#include "spellings.h"

#include <array>
#include <optional>
#include <skeleton_solver_demo/panel_view.h>
#include <string>
#include <string_view>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] bool is_outside_panel(panel_point point);
void open_element(std::string& elements, std::string_view shape, element_class drawn_as);
[[nodiscard]] int get_radius(element_class drawn_as, panel_size size);

void draw_line(panel_canvas& canvas, element_class drawn_as, std::array<std::optional<panel_point>, 2> ends)
{
    auto const [from, to] = ends;
    if (!from || !to)
    {
        count_not_drawn(canvas);
        return;
    }
    if (is_outside_panel(*from) || is_outside_panel(*to))
    {
        ++canvas.outside.value;
    }
    open_element(canvas.elements, "line", drawn_as);
    append_attribute(canvas.elements, "x1", from->x);
    append_attribute(canvas.elements, "y1", from->y);
    append_attribute(canvas.elements, "x2", to->x);
    append_attribute(canvas.elements, "y2", to->y);
    canvas.elements += "/>\n";
}

void draw_circle(panel_canvas& canvas, element_class drawn_as, std::optional<panel_point> centre)
{
    if (!centre)
    {
        count_not_drawn(canvas);
        return;
    }
    if (is_outside_panel(*centre))
    {
        ++canvas.outside.value;
    }
    open_element(canvas.elements, "circle", drawn_as);
    append_attribute(canvas.elements, "cx", centre->x);
    append_attribute(canvas.elements, "cy", centre->y);
    append_attribute(canvas.elements, "r", get_radius(drawn_as, canvas.size));
    canvas.elements += "/>\n";
}

void count_not_drawn(panel_canvas& canvas)
{
    ++canvas.not_drawn.value;
}

bool is_outside_panel(panel_point point)
{
    return point.x < 0 || point.x > units_across_panel || point.y < 0 || point.y > units_across_panel;
}

void open_element(std::string& elements, std::string_view shape, element_class drawn_as)
{
    elements += '<';
    elements += shape;
    elements += " class=\"";
    elements += spell(drawn_as);
    elements += '"';
}

int get_radius(element_class drawn_as, panel_size size)
{
    bool const is_large = size == panel_size::large;
    if (drawn_as == element_class::mark)
    {
        return is_large ? 220 : 400;
    }
    return is_large ? 60 : 110;
}
}
