#pragma once

#include <optional>
#include <skeleton_solver_demo/source_failure.h>

namespace skeleton_solver_tests::detail
{
// The first row of the step bar's arithmetic (demo 32 and 35, viewer 35) that gives another answer than its stated one.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> find_failed_step_row();
}
