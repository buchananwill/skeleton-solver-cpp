#pragma once

#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo
{
struct session;
}

namespace skeleton_solver_demo::detail
{
// An exterior node or edge of the shown solve as the input vertex or edge that the canvas halos for it (canvas 10),
// and every other selection as it is.
[[nodiscard]] selection get_input_selection(session const& shown);
}
