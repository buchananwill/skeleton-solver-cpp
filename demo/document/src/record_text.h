#pragma once

#include <string_view>
#include <vector>

namespace skeleton_solver_demo::detail
{
// Copies of split_at and split_lines in the oracle reader's text_record.cpp and of get_first_word in its
// first_word.cpp, as this library links core alone.
// Every piece between separators, the empty ones included, so that there is always a last one.
[[nodiscard]] std::vector<std::string_view> split_at(std::string_view text, char separator);
// The lines of a text without their line feed or a carriage return before it, and no empty last piece.
[[nodiscard]] std::vector<std::string_view> split_lines(std::string_view text);
[[nodiscard]] std::string_view get_first_word(std::string_view text);
}
