#pragma once

#include <string>

namespace skeleton_solver_demo::detail
{
enum class button_state { enabled, disabled };

// Whether the button was pressed, which a disabled one never is.
[[nodiscard]] bool draw_disableable_button(std::string const& label, button_state drawn);
}
