#pragma once

#include "fp_control_register.h"

#include <gtest/gtest.h>

#include <cfenv>
#include <cstdint>

namespace skeleton_solver_tests
{
struct environment_listener : testing::EmptyTestEventListener
{
    int rounding = std::fegetround();
    std::uint64_t control = read_control_register();

    void OnTestEnd(testing::TestInfo const& info) override;
};

void add_fp_environment_listener();
}
