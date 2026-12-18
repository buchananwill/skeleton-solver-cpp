#include "test_registry.h"

#include "registered_test.h"

#include <gtest/gtest.h>

#include <cstdlib>
#include <iostream>
#include <memory>
#include <source_location>
#include <string>
#include <string_view>
#include <utility>

namespace skeleton_solver_tests
{
void add_test(std::string_view name, test_body body, std::source_location location)
{
    auto const first_dot = name.find('.');
    auto const suite_end = first_dot == std::string_view::npos ? first_dot : name.find('.', first_dot + 1);
    if (suite_end == std::string_view::npos)
    {
        std::cerr << "skeleton_solver_tests: the test name '" << name << "' has fewer than two dots\n";
        std::abort();
    }
    if (!std::in_range<int>(location.line()))
    {
        std::cerr << "skeleton_solver_tests: the line of '" << name << "' does not fit an int\n";
        std::abort();
    }
    std::string const suite{name.substr(0, suite_end)};
    std::string const feature{name.substr(suite_end + 1)};
    testing::RegisterTest(
        suite.c_str(), feature.c_str(), nullptr, nullptr, location.file_name(), static_cast<int>(location.line()),
        [kept = std::move(body)]() -> testing::Test* { return std::make_unique<registered_test>(kept).release(); });
}
}
