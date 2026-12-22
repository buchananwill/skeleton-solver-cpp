#pragma once

#include "viewer_layout.h"

namespace skeleton_solver_demo::detail
{
// The display's scale as the style holds it: Dear ImGui's units to a canvas point.
[[nodiscard]] display_scale get_style_scale();
}
