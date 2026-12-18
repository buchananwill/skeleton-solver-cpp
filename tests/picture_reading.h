#pragma once

#include <skeleton_solver/strong_value.h>

#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using class_counts = std::map<std::string, int>;
using line_list = std::vector<std::array<int, 4>>;   // x1, y1, x2, y2
using centre_list = std::vector<std::array<int, 2>>; // cx, cy
using region_outline = skeleton_solver::strong_value<struct region_outline_tag, std::string>;
using panel_origin = skeleton_solver::strong_value<struct panel_origin_tag, std::array<int, 2>>;
using label_position = skeleton_solver::strong_value<struct label_position_tag, std::array<int, 2>>;

// Where a panel's failed ground is drawn, as what is drawn later covers it.
enum class failed_ground { absent, below_region, above_region };

struct drawn_line
{
    std::string element_class;
    std::array<int, 4> ends{};
};

struct drawn_circle
{
    std::string element_class;
    std::array<int, 2> centre{};
};

struct drawn_panel
{
    std::vector<drawn_line> lines;
    std::vector<drawn_circle> circles;
    std::string label;
    region_outline region;
    panel_origin origin;
    label_position label_at;
    failed_ground ground{};
};

struct drawn_page
{
    std::vector<drawn_panel> panels; // the large one, then the steps
    std::vector<std::string> report;
};

// What a picture holds, read from its bytes: one element to a line.
[[nodiscard]] drawn_page parse_picture(std::string_view picture);
[[nodiscard]] class_counts count_lines(drawn_panel const& panel);
[[nodiscard]] line_list find_lines(drawn_panel const& panel, std::string_view element_class);
[[nodiscard]] centre_list find_circles(drawn_panel const& panel, std::string_view element_class);
}
