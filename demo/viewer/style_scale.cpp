#include "style_scale.h"

#include "viewer_layout.h"

#include <imgui.h>

namespace skeleton_solver_demo::detail
{
display_scale get_style_scale()
{
    return display_scale{ImGui::GetStyle().FontScaleDpi};
}
}
