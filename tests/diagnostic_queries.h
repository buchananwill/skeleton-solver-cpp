#pragma once

#include <skeleton_solver/diagnostic.h>

#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] bool has_diagnostic(std::vector<skeleton_solver::diagnostic> const& reports,
                                  skeleton_solver::diagnostic_kind kind);
}
