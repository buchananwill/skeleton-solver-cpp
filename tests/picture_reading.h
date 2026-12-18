#pragma once

#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct drawn_line
{
    std::string element_class;
    std::array<int, 4> ends{}; // x1, y1, x2, y2
};

struct drawn_circle
{
    std::string element_class;
    std::array<int, 2> centre{}; // cx, cy
};

struct drawn_panel
{
    std::vector<drawn_line> lines;
    std::vector<drawn_circle> circles;
    std::string label;
    bool has_failed_ground{};
};

struct drawn_page
{
    std::vector<drawn_panel> panels; // the large one, then the steps
    std::vector<std::string> report;
};

// What a picture holds, read from its bytes: one element to a line.
[[nodiscard]] drawn_page parse_picture(std::string_view picture);
[[nodiscard]] std::map<std::string, int> count_lines(drawn_panel const& panel);
[[nodiscard]] std::vector<std::array<int, 4>> lines_of(drawn_panel const& panel, std::string_view element_class);
[[nodiscard]] std::vector<std::array<int, 2>> circles_of(drawn_panel const& panel, std::string_view element_class);
}
