#pragma once

#include <string_view>

namespace skeleton_solver_oracle
{
enum class case_roster;

// The word the index writes for the roster.
[[nodiscard]] std::string_view spell(case_roster roster);
}
