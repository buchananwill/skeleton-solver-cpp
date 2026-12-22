#include "panel_widgets.h"
#include "panels.h"
#include "viewer_state.h"

#include <imgui.h>
#include <skeleton_solver_demo/inspection.h>
#include <string>

namespace skeleton_solver_demo::detail
{
void draw_inspection_panel(viewer_state& state)
{
    ImGui::SeparatorText("inspection");
    for (std::string const& line : compose_inspection(state.current))
    {
        draw_wrapped_text(line);
    }
}
}
