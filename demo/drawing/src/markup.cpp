#include "markup.h"

#include "number_text.h"
#include "spellings.h"

#include <array>
#include <cstdint>
#include <skeleton_solver_demo/element_class.h>
#include <string>
#include <string_view>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::string_view spell(element_shape shape);
[[nodiscard]] std::string_view spell(text_role role);

box_size make_square(int side)
{
    return box_size{.width = box_width{side}, .height = box_height{side}};
}

void append_attribute(std::string& markup, attribute_name name, std::int64_t value)
{
    markup += ' ';
    markup += name.value;
    markup += "=\"";
    markup += make_integer_text(value);
    markup += '"';
}

void open_element(std::string& markup, element_shape shape, element_class drawn_as)
{
    markup += '<';
    markup += spell(shape);
    markup += " class=\"";
    markup += spell(drawn_as);
    markup += '"';
}

void append_line(std::string& markup, element_class drawn_as, std::array<markup_point, 2> ends)
{
    auto const [from, to] = ends;
    open_element(markup, element_shape::line, drawn_as);
    append_attribute(markup, attribute_name{"x1"}, from.x);
    append_attribute(markup, attribute_name{"y1"}, from.y);
    append_attribute(markup, attribute_name{"x2"}, to.x);
    append_attribute(markup, attribute_name{"y2"}, to.y);
    markup += "/>\n";
}

void append_circle(std::string& markup, element_class drawn_as, markup_point centre, circle_radius radius)
{
    open_element(markup, element_shape::circle, drawn_as);
    append_attribute(markup, attribute_name{"cx"}, centre.x);
    append_attribute(markup, attribute_name{"cy"}, centre.y);
    append_attribute(markup, attribute_name{"r"}, radius.value);
    markup += "/>\n";
}

void append_box(std::string& markup, markup_point corner, box_size size)
{
    append_attribute(markup, attribute_name{"x"}, corner.x);
    append_attribute(markup, attribute_name{"y"}, corner.y);
    append_attribute(markup, attribute_name{"width"}, size.width.value);
    append_attribute(markup, attribute_name{"height"}, size.height.value);
}

void append_view_box(std::string& markup, box_size size)
{
    markup += " viewBox=\"0 0 ";
    markup += make_integer_text(size.width.value);
    markup += ' ';
    markup += make_integer_text(size.height.value);
    markup += '"';
}

void append_painted_box(std::string& markup, box_paint paint, markup_point corner, box_size size)
{
    markup += "<rect ";
    markup += paint.value;
    append_box(markup, corner, size);
    markup += "/>\n";
}

void append_filled_path(std::string& markup, element_class drawn_as, text_content path_data)
{
    open_element(markup, element_shape::path, drawn_as);
    markup += R"( fill-rule="evenodd" d=")";
    markup += path_data.value;
    markup += "\"/>\n";
}

// Every content is fixed words, enumerators' spellings and numbers, so none needs escaping.
void append_text(std::string& markup, text_role role, markup_point at, text_content content)
{
    markup += "<text class=\"";
    markup += spell(role);
    markup += '"';
    append_attribute(markup, attribute_name{"x"}, at.x);
    append_attribute(markup, attribute_name{"y"}, at.y);
    markup += '>';
    markup += content.value;
    markup += "</text>\n";
}

std::string_view spell(element_shape shape)
{
    switch (shape)
    {
    case element_shape::line:
        return "line";
    case element_shape::circle:
        return "circle";
    case element_shape::rect:
        return "rect";
    case element_shape::path:
        return "path";
    }
    return "unknown";
}

std::string_view spell(text_role role)
{
    switch (role)
    {
    case text_role::report:
        return "report";
    case text_role::name:
        return "name";
    case text_role::label:
        return "label";
    }
    return "unknown";
}
}
