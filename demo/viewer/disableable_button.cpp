#include "disableable_button.h"

#include <imgui.h>
#include <string>

namespace skeleton_solver_demo::detail
{
bool draw_disableable_button(std::string const& label, button_state drawn)
{
    ImGui::BeginDisabled(drawn == button_state::disabled);
    bool const is_pressed = ImGui::Button(label.c_str());
    ImGui::EndDisabled();
    return is_pressed;
}
}
