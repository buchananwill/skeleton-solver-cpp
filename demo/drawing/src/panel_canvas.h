#pragma once

#include <skeleton_solver/strong_value.h>

#include <array>
#include <optional>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/panel_view.h>
#include <string>

namespace skeleton_solver_demo::detail
{
enum class panel_size { large, step };

using not_drawn_count = skeleton_solver::strong_value<struct not_drawn_count_tag, int>;
using outside_count = skeleton_solver::strong_value<struct outside_count_tag, int>;

struct panel_drawing // one panel's elements as they are drawn, and what its label counts
{
    panel_size size{};
    std::string elements;
    not_drawn_count not_drawn;
    outside_count outside;
};

struct panel_canvas // a drawing and the view its points are mapped by
{
    panel_view view;
    panel_drawing drawing;
};

// A line with an end that is nothing is counted as not drawn, and one with an end outside the panel as outside.
void draw_line(panel_canvas& canvas, element_class drawn_as, std::array<std::optional<panel_point>, 2> ends);
void draw_dot_or_ring(panel_canvas& canvas, element_class drawn_as, std::optional<panel_point> centre);
void draw_failed_ground(panel_canvas& canvas);
void count_not_drawn(panel_canvas& canvas);
}
