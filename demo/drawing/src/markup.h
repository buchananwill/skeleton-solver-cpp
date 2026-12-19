#pragma once

#include <skeleton_solver/strong_value.h>

#include <array>
#include <cstdint>
#include <skeleton_solver_demo/element_class.h>
#include <string>
#include <string_view>

namespace skeleton_solver_demo::detail
{
enum class element_shape { line, circle, rect, path };
enum class text_role { report, name, label };

struct markup_point // in the units of the element that holds it, y down
{
    std::int64_t x{};
    std::int64_t y{};
};

using box_width = skeleton_solver::strong_value<struct box_width_tag, std::int64_t>;
using box_height = skeleton_solver::strong_value<struct box_height_tag, std::int64_t>;

struct box_size
{
    box_width width;
    box_height height;
};

using circle_radius = skeleton_solver::strong_value<struct circle_radius_tag, int>;
using box_paint = skeleton_solver::strong_value<struct box_paint_tag, std::string_view>; // a box's attributes
using attribute_name = skeleton_solver::strong_value<struct attribute_name_tag, std::string_view>;
using text_content = skeleton_solver::strong_value<struct text_content_tag, std::string_view>;

[[nodiscard]] box_size make_square(int side);

// ` name="value"`, as an SVG element takes it.
void append_attribute(std::string& markup, attribute_name name, std::int64_t value);
// `<shape class="..."`, left open for its attributes.
void open_element(std::string& markup, element_shape shape, element_class drawn_as);
void append_line(std::string& markup, element_class drawn_as, std::array<markup_point, 2> ends);
void append_circle(std::string& markup, element_class drawn_as, markup_point centre, circle_radius radius);
// The `x`, `y`, `width` and `height` of a box from its top left corner.
void append_box(std::string& markup, markup_point corner, box_size size);
void append_view_box(std::string& markup, box_size size);
// A box of no class, painted by the attributes given.
void append_painted_box(std::string& markup, box_paint paint, markup_point corner, box_size size);
// A path of a class, filled by the even-odd rule.
void append_filled_path(std::string& markup, element_class drawn_as, text_content path_data);
void append_text(std::string& markup, text_role role, markup_point at, text_content content);
}
