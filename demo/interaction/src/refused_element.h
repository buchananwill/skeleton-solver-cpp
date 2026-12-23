#pragma once

#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver
{
struct input_refusal;
}

namespace skeleton_solver_demo::detail
{
// Sets the input element that the refusal names, an index with no loop named being the outline's, or nothing where it
// names none. Writes in place, as GCC's -Wmaybe-uninitialized rejects the copy of a returned selection that holds only
// a loop.
void set_refused_element(selection& element, skeleton_solver::input_refusal const& refused);
}
