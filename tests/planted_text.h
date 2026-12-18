#pragma once

#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <variant>

namespace skeleton_solver_tests::detail
{
using replaced_lines = skeleton_solver::strong_value<struct replaced_lines_tag, std::string_view>;
using replacing_text = skeleton_solver::strong_value<struct replacing_text_tag, std::string_view>;

// The text with the one run of whole lines that reads `from` replaced by none or several lines; nothing where `from`
// does not occur exactly once.
[[nodiscard]] std::optional<std::string> replace_lines(std::string_view text, replaced_lines from, replacing_text to);

[[nodiscard]] testing::AssertionResult has_fault(std::optional<skeleton_solver_oracle::read_failure> found,
                                                 skeleton_solver_oracle::read_fault fault, int line);

template <typename Value>
[[nodiscard]] std::optional<skeleton_solver_oracle::read_failure>
get_failure(skeleton_solver_oracle::read_result<Value> const& result)
{
    if (!std::holds_alternative<skeleton_solver_oracle::read_failure>(result))
    {
        return std::nullopt;
    }
    return std::get<skeleton_solver_oracle::read_failure>(result);
}
}
