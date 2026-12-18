#include "same_bits.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <bit>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>

namespace skeleton_solver_tests
{
namespace detail
{
void add_same_test(std::string_view name, double left, double right);
void add_different_test(std::string_view name, double left, double right);
}

void add_same_bits_tests()
{
    double const quiet_nan = std::numeric_limits<double>::quiet_NaN();
    auto const other_nan = std::bit_cast<double>(std::bit_cast<std::uint64_t>(quiet_nan) + 1);

    detail::add_same_test("equal", 1.0, 1.0);
    detail::add_same_test("same_nan", quiet_nan, quiet_nan);
    detail::add_different_test("differing", 1.0, 2.0);
    detail::add_different_test("signed_zero", 0.0, -0.0);
    detail::add_different_test("nan_payload", quiet_nan, other_nan);

    add_test("skeleton.same_bits.number_matches_any_nan", [] {
        double const nan = std::numeric_limits<double>::quiet_NaN();
        auto const payload = std::bit_cast<double>(std::bit_cast<std::uint64_t>(nan) + 1);
        EXPECT_TRUE(have_same_number("left", "right", nan, payload));
        EXPECT_FALSE(have_same_number("left", "right", nan, 1.0));
        EXPECT_FALSE(have_same_number("left", "right", 1.0, nan));
        EXPECT_FALSE(have_same_number("left", "right", 0.0, -0.0));
    });
    add_test("skeleton.same_bits.message_pads_bits_and_signs_zero", [] {
        auto const result = have_same_bits("left", "right", 0.0, -0.0);
        EXPECT_FALSE(result);
        EXPECT_EQ(std::string_view{result.message()},
                  "left is 0 (0x0000000000000000) and right is -0 (0x8000000000000000)");
    });
    add_test("skeleton.same_bits.message_shows_seventeen_digits", [] {
        auto const result = have_same_bits("left", "right", 1.0, 0.1);
        EXPECT_FALSE(result);
        EXPECT_EQ(std::string_view{result.message()},
                  "left is 1 (0x3ff0000000000000) and right is 0.10000000000000001 (0x3fb999999999999a)");
    });
}

namespace detail
{
void add_same_test(std::string_view name, double left, double right)
{
    add_test("skeleton.same_bits." + std::string{name},
             [left, right] { EXPECT_TRUE(have_same_bits("left", "right", left, right)); });
}

void add_different_test(std::string_view name, double left, double right)
{
    add_test("skeleton.same_bits." + std::string{name},
             [left, right] { EXPECT_FALSE(have_same_bits("left", "right", left, right)); });
}
}
}
