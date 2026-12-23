#pragma once

#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo
{
struct session;

// An exterior node or edge of the shown solve as the input vertex or edge that the canvas halos for it (canvas 10),
// the first of them where there are several, and every other selection as it is, as is every selection while solving.
[[nodiscard]] selection get_input_selection(session const& shown);
}
