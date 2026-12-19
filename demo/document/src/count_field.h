#pragma once

#include <optional>
#include <string_view>

namespace skeleton_solver_demo::detail
{
// Whole digits without a leading zero that fit an int, which is what a file's counts and places are.
[[nodiscard]] std::optional<int> parse_count(std::string_view text);
}
