#pragma once

#include "element_class.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/input_refusal.h>

#include <string_view>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::string_view spell(element_class drawn_as);
[[nodiscard]] std::string_view spell(skeleton_solver::refusal_kind kind);
[[nodiscard]] std::string_view spell(skeleton_solver::diagnostic_kind kind);
[[nodiscard]] std::string_view spell(skeleton_solver::causality_oracle oracle);
}
