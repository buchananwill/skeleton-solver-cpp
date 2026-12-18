#pragma once

#include <gtest/gtest.h>

#include <functional>
#include <source_location>
#include <string_view>

namespace skeleton_solver_tests
{
using test_body = std::function<void()>;

void add_test(std::string_view name, test_body body, std::source_location location = std::source_location::current());

[[nodiscard]] testing::AssertionResult have_same_bits(std::string_view left_text, std::string_view right_text,
                                                      double left, double right);
}
