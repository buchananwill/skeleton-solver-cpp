#include "picture_reading.h"

#include <skeleton_solver/strong_value.h>

#include <array>
#include <charconv>
#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using attribute_name = skeleton_solver::strong_value<struct picture_attribute_tag, std::string_view>;

[[nodiscard]] std::string_view get_attribute(std::string_view element, attribute_name name);
[[nodiscard]] int get_number(std::string_view element, attribute_name name);
[[nodiscard]] std::array<int, 2> get_position(std::string_view element);
[[nodiscard]] std::string_view get_content(std::string_view element);
void read_panel_element(drawn_panel& panel, std::string_view element);
void read_page_element(drawn_page& page, std::string_view element);
template <typename Value, typename Element, typename Projection>
[[nodiscard]] std::vector<Value> find_by_class(std::vector<Element> const& elements, std::string_view element_class,
                                               Projection project);

drawn_page parse_picture(std::string_view picture)
{
    drawn_page page;
    bool is_in_panel = false;
    while (!picture.empty())
    {
        std::size_t const end = picture.find('\n');
        std::string_view const element = picture.substr(0, end);
        picture.remove_prefix(end == std::string_view::npos ? picture.size() : end + 1);
        if (element.starts_with("<svg class=\"panel "))
        {
            page.panels.emplace_back().origin = panel_origin{get_position(element)};
            is_in_panel = true;
        }
        else if (element == "</svg>")
        {
            is_in_panel = false;
        }
        else if (is_in_panel)
        {
            read_panel_element(page.panels.back(), element);
        }
        else
        {
            read_page_element(page, element);
        }
    }
    return page;
}

class_counts count_lines(drawn_panel const& panel)
{
    class_counts counts;
    for (auto const& line : panel.lines)
    {
        ++counts[line.element_class];
    }
    return counts;
}

line_list find_lines(drawn_panel const& panel, std::string_view element_class)
{
    return find_by_class<std::array<int, 4>>(panel.lines, element_class, &drawn_line::ends);
}

centre_list find_circles(drawn_panel const& panel, std::string_view element_class)
{
    return find_by_class<std::array<int, 2>>(panel.circles, element_class, &drawn_circle::centre);
}

template <typename Value, typename Element, typename Projection>
std::vector<Value> find_by_class(std::vector<Element> const& elements, std::string_view element_class,
                                 Projection project)
{
    std::vector<Value> found;
    for (auto const& element : elements)
    {
        if (element.element_class == element_class)
        {
            found.push_back(std::invoke(project, element));
        }
    }
    return found;
}

// The value of ` name="..."`, or nothing.
std::string_view get_attribute(std::string_view element, attribute_name name)
{
    std::string opening{" "};
    opening.append(name.value).append("=\"");
    std::size_t const at = element.find(opening);
    if (at == std::string_view::npos)
    {
        return {};
    }
    std::string_view const value = element.substr(at + opening.size());
    return value.substr(0, value.find('"'));
}

int get_number(std::string_view element, attribute_name name)
{
    std::string_view const value = get_attribute(element, name);
    int number = 0;
    static_cast<void>(std::from_chars(value.data(), value.data() + value.size(), number));
    return number;
}

std::array<int, 2> get_position(std::string_view element)
{
    return {get_number(element, attribute_name{"x"}), get_number(element, attribute_name{"y"})};
}

std::string_view get_content(std::string_view element)
{
    std::size_t const start = element.find('>') + 1;
    return element.substr(start, element.find('<', start) - start);
}

void read_panel_element(drawn_panel& panel, std::string_view element)
{
    std::string const element_class{get_attribute(element, attribute_name{"class"})};
    if (element.starts_with("<line "))
    {
        panel.lines.push_back(
            drawn_line{.element_class = element_class,
                       .ends = {get_number(element, attribute_name{"x1"}), get_number(element, attribute_name{"y1"}),
                                get_number(element, attribute_name{"x2"}), get_number(element, attribute_name{"y2"})}});
    }
    else if (element.starts_with("<circle "))
    {
        panel.circles.push_back(drawn_circle{
            .element_class = element_class,
            .centre = {get_number(element, attribute_name{"cx"}), get_number(element, attribute_name{"cy"})}});
    }
    else if (element.starts_with("<path "))
    {
        panel.region = region_outline{std::string{get_attribute(element, attribute_name{"d"})}};
    }
    else if (element_class == "failed")
    {
        panel.ground = panel.region.value.empty() ? failed_ground::below_region : failed_ground::above_region;
    }
}

void read_page_element(drawn_page& page, std::string_view element)
{
    std::string_view const text_class = get_attribute(element, attribute_name{"class"});
    if (!element.starts_with("<text "))
    {
        return;
    }
    bool const is_panel_label = text_class == "label" && !page.panels.empty();
    if (text_class == "report")
    {
        page.report.emplace_back(get_content(element));
    }
    else if (is_panel_label)
    {
        page.panels.back().label = get_content(element);
        page.panels.back().label_at = label_position{get_position(element)};
    }
}
}
