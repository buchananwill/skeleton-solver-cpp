#pragma once

#include <skeleton_solver/strong_value.h>

#include <skeleton_solver_oracle/read_result.h>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
using skeleton_solver::strong_value;

using file_format = strong_value<struct file_format_tag, std::string_view>; // a file's whole first line

struct text_record
{
    int line{};
    std::string_view text; // borrows the text it was read from
};

// The records between the first line and `end`.
[[nodiscard]] read_result<std::vector<text_record>> read_records(std::string_view text, file_format format);
[[nodiscard]] std::vector<std::string_view> split_tokens(std::string_view text);
}
