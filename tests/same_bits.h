#pragma once

#include <gtest/gtest.h>

#include <string_view>

namespace skeleton_solver_tests
{
[[nodiscard]] testing::AssertionResult have_same_bits(std::string_view left_text, std::string_view right_text,
                                                      double left, double right);
// As `have_same_bits`, but any NaN matches any other, as a NaN's payload is no contract.
[[nodiscard]] testing::AssertionResult have_same_number(std::string_view left_text, std::string_view right_text,
                                                        double left, double right);
}
