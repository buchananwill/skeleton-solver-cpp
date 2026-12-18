#pragma once

#include <string_view>

namespace skeleton_solver
{
enum class diagnostic_kind;
}

namespace skeleton_solver_oracle
{
// The word the oracle's files spell the kind with, and nothing for a kind they do not name.
[[nodiscard]] std::string_view spell(skeleton_solver::diagnostic_kind kind);
}
