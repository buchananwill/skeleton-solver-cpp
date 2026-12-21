#pragma once

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <utility>
#include <variant>

namespace skeleton_solver_tests
{
// The value read, or nothing and a test failure that gives the failure's message.
template <typename Value>
[[nodiscard]] std::optional<Value> expect_read(std::variant<Value, skeleton_solver_demo::source_failure> result)
{
    if (std::holds_alternative<skeleton_solver_demo::source_failure>(result))
    {
        ADD_FAILURE() << std::get<skeleton_solver_demo::source_failure>(result).message;
        return std::nullopt;
    }
    return std::get<Value>(std::move(result));
}
}

namespace skeleton_solver_tests::detail
{
// The message of the failure a read gave, or a test failure where it gave its value instead.
template <typename Value>
[[nodiscard]] std::string get_failure_message(std::variant<Value, skeleton_solver_demo::source_failure> const& read)
{
    if (!std::holds_alternative<skeleton_solver_demo::source_failure>(read))
    {
        ADD_FAILURE() << "the read gave its value";
        return {};
    }
    return std::get<skeleton_solver_demo::source_failure>(read).message;
}
}
