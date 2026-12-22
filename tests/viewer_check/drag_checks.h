#pragma once

#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>

namespace skeleton_solver_tests::detail
{
// Opens the case, presses its outline's first vertex, moves and releases, as SDL events, and holds the drag to
// `make_drag_edit`'s position and one committed state (exit 6). A second drag is held through the wheel, a right-button
// pan, F, a redo of nothing and H on the shape's edge, none of which may move the view or end it.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> find_failed_drag(std::string const& case_file);
}
