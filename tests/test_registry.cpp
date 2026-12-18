#include "test_registry.h"

#include "fail_run.h"
#include "registered_test.h"

#include <gtest/gtest.h>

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
        fail_run("the test name '" + std::string{name} + "' has fewer than two dots");
    }
    if (!std::in_range<int>(location.line()))
    {
        fail_run("the line of '" + std::string{name} + "' does not fit an int");
    }
    std::string const suite{name.substr(0, suite_end)};
    std::string const feature{name.substr(suite_end + 1)};
    testing::RegisterTest(
        suite.c_str(), feature.c_str(), nullptr, nullptr, location.file_name(), static_cast<int>(location.line()),
        [kept = std::move(body)]() -> testing::Test* { return std::make_unique<registered_test>(kept).release(); });
}
}
