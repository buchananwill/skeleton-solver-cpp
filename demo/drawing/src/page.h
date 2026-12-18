#pragma once

#include "panel_canvas.h"

#include <span>
#include <string>
#include <vector>

namespace skeleton_solver_demo::detail
{
struct labelled_panel
{
    std::string label; // `result`, `input` or `step <s>`
    panel_drawing drawing;
};

// The whole file: the first panel large, the report and the key beside it, then the steps five to a row.
[[nodiscard]] std::string compose_page(std::vector<std::string> const& report, std::span<labelled_panel const> panels);
}
