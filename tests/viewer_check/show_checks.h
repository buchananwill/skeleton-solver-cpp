#pragma once

#include <optional>
#include <skeleton_solver_demo/source_failure.h>

namespace skeleton_solver_tests::detail
{
// The first row of the rule for showing the window (viewer 28) that gives another answer than its stated one.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> find_failed_show_row();
}
