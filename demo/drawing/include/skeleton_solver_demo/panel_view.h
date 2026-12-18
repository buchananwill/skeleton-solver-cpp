#pragma once

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <optional>

namespace skeleton_solver_demo
{
using skeleton_solver::strong_value;

struct scene;

struct panel_point // a panel is 10000 units square, y down
{
    int x{};
    int y{};
};

using view_unit = strong_value<struct view_unit_tag, double>; // caller's length per panel unit

struct panel_view
{
    panel_point inset; // first, so that no point brace-initialises a view
    skeleton_solver::vector2 top_left;
    view_unit unit{1};
};

// Nothing where the scene has no finite input vertex or an extent that is not finite.
[[nodiscard]] std::optional<panel_view> fit_view(scene const& drawn);
// Nothing where the point is not finite or maps beyond 1,000,000 units in either axis.
[[nodiscard]] std::optional<panel_point> map_point(panel_view const& view, skeleton_solver::vector2 point);
}
