#pragma once

#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using dash_list = std::vector<skeleton_solver_demo::canvas_segment>;
using selected_dot_radius = skeleton_solver::strong_value<struct selected_dot_radius_tag, double>;

struct size_row
{
    std::string name;
    skeleton_solver_demo::element_class drawn_as{};
    skeleton_solver_demo::stroke_width stroke;
    skeleton_solver_demo::dot_radius dot;
    selected_dot_radius selected_dot;
};

struct dash_row
{
    std::string name;
    skeleton_solver_demo::canvas_segment line;
    dash_list expected;
};

// A line along the x axis from the origin: it has this many dashes, and this is the last of them.
struct long_dash_row
{
    std::string name;
    double length{};
    std::size_t dashes{};
    skeleton_solver_demo::canvas_segment last_dash;
};

struct heading_row
{
    std::string name;
    skeleton_solver_demo::canvas_segment line;
    std::optional<skeleton_solver_demo::segment_heading> expected;
};

// A dash along a slant is no dyadic fraction.
inline constexpr double dash_tolerance = 1e-9;

[[nodiscard]] std::vector<size_row> make_size_rows();
[[nodiscard]] std::vector<dash_row> make_dash_rows();
[[nodiscard]] std::vector<long_dash_row> make_long_dash_rows();
[[nodiscard]] std::vector<heading_row> make_heading_rows();
}
