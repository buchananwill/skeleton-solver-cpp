#include "picture_reading.h"

#include <array>
#include <charconv>
#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] std::string_view get_attribute(std::string_view element, std::string_view name);
[[nodiscard]] int get_number(std::string_view element, std::string_view name);
[[nodiscard]] std::string_view get_content(std::string_view element);
void read_panel_element(drawn_panel& panel, std::string_view element);
void read_page_element(drawn_page& page, std::string_view element);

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
            page.panels.emplace_back();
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

std::map<std::string, int> count_lines(drawn_panel const& panel)
{
    std::map<std::string, int> counts;
    for (auto const& line : panel.lines)
    {
        ++counts[line.element_class];
    }
    return counts;
}

std::vector<std::array<int, 4>> lines_of(drawn_panel const& panel, std::string_view element_class)
{
    std::vector<std::array<int, 4>> found;
    for (auto const& line : panel.lines)
    {
        if (line.element_class == element_class)
        {
            found.push_back(line.ends);
        }
    }
    return found;
}

std::vector<std::array<int, 2>> circles_of(drawn_panel const& panel, std::string_view element_class)
{
    std::vector<std::array<int, 2>> found;
    for (auto const& circle : panel.circles)
    {
        if (circle.element_class == element_class)
        {
            found.push_back(circle.centre);
        }
    }
    return found;
}

// The value of ` name="..."`, or nothing.
std::string_view get_attribute(std::string_view element, std::string_view name)
{
    std::string opening{" "};
    opening.append(name).append("=\"");
    std::size_t const at = element.find(opening);
    if (at == std::string_view::npos)
    {
        return {};
    }
    std::string_view const value = element.substr(at + opening.size());
    return value.substr(0, value.find('"'));
}

int get_number(std::string_view element, std::string_view name)
{
    std::string_view const value = get_attribute(element, name);
    int number = 0;
    static_cast<void>(std::from_chars(value.data(), value.data() + value.size(), number));
    return number;
}

std::string_view get_content(std::string_view element)
{
    std::size_t const start = element.find('>') + 1;
    return element.substr(start, element.find('<', start) - start);
}

void read_panel_element(drawn_panel& panel, std::string_view element)
{
    std::string const element_class{get_attribute(element, "class")};
    if (element.starts_with("<line "))
    {
        panel.lines.push_back(drawn_line{.element_class = element_class,
                                         .ends = {get_number(element, "x1"), get_number(element, "y1"),
                                                  get_number(element, "x2"), get_number(element, "y2")}});
    }
    else if (element.starts_with("<circle "))
    {
        panel.circles.push_back(drawn_circle{.element_class = element_class,
                                             .centre = {get_number(element, "cx"), get_number(element, "cy")}});
    }
    else if (element_class == "failed")
    {
        panel.has_failed_ground = true;
    }
}

void read_page_element(drawn_page& page, std::string_view element)
{
    std::string_view const text_class = get_attribute(element, "class");
    if (!element.starts_with("<text "))
    {
        return;
    }
    if (text_class == "report")
    {
        page.report.emplace_back(get_content(element));
    }
    else if (text_class == "label" && !page.panels.empty())
    {
        page.panels.back().label = get_content(element);
    }
}
}
