#include "key_focus.h"

#include <imgui.h>

namespace skeleton_solver_demo::detail
{
bool may_keys_act()
{
    return !ImGui::GetIO().WantTextInput;
}
}
