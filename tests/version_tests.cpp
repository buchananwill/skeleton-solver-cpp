#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/version.h>

#include <gtest/gtest.h>

#include <string>

namespace skeleton_solver_tests
{
void add_version_tests()
{
    add_test("skeleton.version.consistent", [] {
        std::string const numbers = std::to_string(skeleton_solver::version_major) + "."
                                    + std::to_string(skeleton_solver::version_minor) + "."
                                    + std::to_string(skeleton_solver::version_patch);
        bool const is_consistent =
            skeleton_solver::version_string == numbers || skeleton_solver::version_string == numbers + "-dev";
        EXPECT_TRUE(is_consistent) << "version_string is " << skeleton_solver::version_string << " and the numbers are "
                                   << numbers;
    });
}
}
