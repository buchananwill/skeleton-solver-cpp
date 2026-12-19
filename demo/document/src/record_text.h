#pragma once

#include <string_view>
#include <vector>

namespace skeleton_solver_demo::detail
{
// Every piece between separators, the empty ones included, so that there is always a last one.
[[nodiscard]] std::vector<std::string_view> split_at(std::string_view text, char separator);
// The lines of a text without their line feed or a carriage return before it, and no empty last piece.
[[nodiscard]] std::vector<std::string_view> split_lines(std::string_view text);
[[nodiscard]] std::string_view get_first_word(std::string_view text);
}
