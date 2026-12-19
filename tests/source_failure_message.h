#pragma once

#include <gtest/gtest.h>

#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <variant>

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
