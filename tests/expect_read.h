#pragma once

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <utility>
#include <variant>

namespace skeleton_solver_tests
{
// The value read, or nothing and a test failure that names the fault and its line.
template <typename Value>
[[nodiscard]] std::optional<Value> expect_read(skeleton_solver_oracle::read_result<Value> result)
{
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(result))
    {
        auto const failure = std::get<skeleton_solver_oracle::read_failure>(result);
        ADD_FAILURE() << skeleton_solver_oracle::spell(failure.fault) << " at line " << failure.line;
        return std::nullopt;
    }
    return std::get<Value>(std::move(result));
}
}
