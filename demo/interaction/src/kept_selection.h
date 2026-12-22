#pragma once

#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/solve_input.h>

namespace skeleton_solver_demo::detail
{
// A selection follows what it names through an edit (demo 41): an input vertex, edge or loop takes the index the edit
// gives it, one the edit removes is cleared, an inserted vertex is selected, and one the input does not hold is
// cleared. A graph element's selection passes through, for drop_graph_selection to decide.
[[nodiscard]] selection follow_edit(selection previous, edit change, solve_input const& edited);
// The same where the edit is taken back, and `original` is the input it was made on.
[[nodiscard]] selection follow_edit_back(selection previous, edit change, solve_input const& original);
// A graph element's selection does not outlive a change of the input, whose ids belong to another solve.
[[nodiscard]] selection drop_graph_selection(selection previous);
}
