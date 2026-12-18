#pragma once

#include "panel_canvas.h"

#include <string>
#include <vector>

namespace skeleton_solver_demo::detail
{
struct labelled_panel
{
    std::string label; // `result`, `input` or `step <s>`
    panel_canvas canvas;
};

// The whole file: the large panel, the report and the key beside it, then the steps five to a row.
[[nodiscard]] std::string compose_page(std::vector<std::string> const& report, labelled_panel const& large,
                                       std::vector<labelled_panel> const& steps);
}
