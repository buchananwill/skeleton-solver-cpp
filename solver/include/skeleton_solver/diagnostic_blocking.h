#pragma once

namespace skeleton_solver
{
enum class diagnostic_kind;

[[nodiscard]] bool is_blocking(diagnostic_kind kind);
}
