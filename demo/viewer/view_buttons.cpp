#include "canvas_commands.h"
#include "panels.h"
#include "viewer_state.h"

#include <imgui.h>

namespace skeleton_solver_demo::detail
{
void draw_view_buttons(viewer_state& state)
{
    if (ImGui::Button("show unit size"))
    {
        show_unit_size(state);
    }
    ImGui::SameLine();
    if (ImGui::Button("fit shape"))
    {
        fit_shape(state);
    }
}
}
