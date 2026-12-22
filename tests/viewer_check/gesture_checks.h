#pragma once

#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>

namespace skeleton_solver_tests::detail
{
// Each row opens the case, a holed one, afresh and drives a gesture or a key as SDL events: an armed click and H add a
// hole (viewer 36 and 37), a double click inserts a vertex (canvas 18), Delete and Shift+Delete take a selected input
// or exterior element (canvas 10), the undo, redo, view and step keys act (viewer 22), and no step key moves the step
// of a case that shows no snapshot (demo 33).
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> find_failed_gesture(std::string const& case_file);
}
