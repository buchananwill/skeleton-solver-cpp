#pragma once

#include <optional>
#include <skeleton_solver_demo/panel_view.h>
#include <string>
#include <vector>

namespace skeleton_solver_demo
{
struct scene;
}

namespace skeleton_solver_demo::detail
{
// A line for the outcome, one where there is no view to draw in, then one for each diagnostic in order.
[[nodiscard]] std::vector<std::string> compose_report(scene const& drawn, std::optional<panel_view> const& view);
}
