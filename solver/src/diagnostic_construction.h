#pragma once

#include "skeleton_solver/diagnostic.h"

#include <string_view>

namespace skeleton_solver::detail
{
// A diagnostic that names no causality violation.
[[nodiscard]] diagnostic make_diagnostic(diagnostic_kind kind, std::string_view sentence);
}
