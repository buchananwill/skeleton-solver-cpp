#pragma once

#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo
{
struct solve_input;

namespace detail
{
// The selection once the shown input has changed: a graph element's is cleared, and an input element's stays where
// the input still holds what it names (demo 41).
[[nodiscard]] selection keep_selection_after_change(selection previous, solve_input const& changed);
// As above, where this edit made the change: an inserted vertex is selected, and a deleted one is not.
[[nodiscard]] selection keep_selection_after_edit(selection previous, solve_input const& edited, edit change);
}
}
