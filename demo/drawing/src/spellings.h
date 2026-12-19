#pragma once

#include <string_view>

namespace skeleton_solver
{
enum class causality_oracle;
enum class diagnostic_kind;
enum class refusal_kind;
}

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::string_view spell(skeleton_solver::refusal_kind kind);
[[nodiscard]] std::string_view spell(skeleton_solver::diagnostic_kind kind);
[[nodiscard]] std::string_view spell(skeleton_solver::causality_oracle oracle);
}
