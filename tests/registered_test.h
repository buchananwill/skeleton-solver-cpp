#pragma once

#include "test_registry.h"

#include <gtest/gtest.h>

#include <utility>

namespace skeleton_solver_tests
{
struct registered_test : testing::Test
{
    test_body body;

    explicit registered_test(test_body initial) : body(std::move(initial)) {}
    void TestBody() override
    {
        body();
    }
};
}
