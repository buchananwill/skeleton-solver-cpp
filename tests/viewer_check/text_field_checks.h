#pragma once

#include <optional>
#include <skeleton_solver_demo/source_failure.h>

namespace skeleton_solver_tests::detail
{
struct case_window;

// Delete takes no vertex while a text field has the focus, and takes it once Escape has let the field go (viewer 23).
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> find_acting_key_in_field(case_window& window);
}
