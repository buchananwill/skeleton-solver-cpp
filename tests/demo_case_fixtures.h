#pragma once

#include "planted_text.h"

#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_demo
{
struct solve_input;
}

namespace skeleton_solver_tests::detail
{
using case_text = skeleton_solver::strong_value<struct case_text_tag, std::string>;
using failure_message = skeleton_solver::strong_value<struct failure_message_tag, std::string>;
using text_lines = std::vector<std::string>;

enum class line_ending { line_feed, carriage_return_line_feed };

// The triangle (0, 0), (4, 0), (0, 3) at default options, line by line; the line numbers of the rows are its own.
[[nodiscard]] text_lines make_base_lines();
[[nodiscard]] case_text join_lines(text_lines const& lines, line_ending ending = line_ending::line_feed);
// The base text with the one run of whole lines that reads `from` replaced; nothing where `from` is not there once.
[[nodiscard]] std::optional<case_text> plant_in_base(replaced_lines from, replacing_text to);
[[nodiscard]] testing::AssertionResult is_planted(std::optional<case_text> const& text);
[[nodiscard]] skeleton_solver_demo::solve_input make_base_input();
// The base input with its weights, both floors and its winding given.
[[nodiscard]] skeleton_solver_demo::solve_input make_given_input();
}
