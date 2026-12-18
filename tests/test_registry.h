#pragma once

#include <functional>
#include <source_location>
#include <string_view>

namespace skeleton_solver_tests
{
using test_body = std::function<void()>;

void add_test(std::string_view name, test_body body, std::source_location location = std::source_location::current());
}
