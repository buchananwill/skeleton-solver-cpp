#pragma once

#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>

namespace skeleton_solver_tests::detail
{
struct case_window;

// Presses the outline's first vertex in a window whose canvas is framed, moves and releases, as SDL events, and holds
// the drag to `make_drag_edit`'s position and one committed state (exit 6).
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> find_wrong_drag_of_first_vertex(case_window& window);
// Opens the case and holds a drag through the wheel, a right-button pan, F, a redo of nothing and H on the shape's
// edge, none of which may move the view or end it.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure>
find_interrupted_drag_in_new_window(std::string const& case_file);
}
