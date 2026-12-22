#pragma once

namespace skeleton_solver_demo::detail
{
// Whether a key may act on the canvas: none does while a text field has the focus (viewer 23).
[[nodiscard]] bool may_keys_act();
}
