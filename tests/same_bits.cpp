#include "same_bits.h"

#include "hex_digits.h"

#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace skeleton_solver_tests
{
namespace detail
{
std::string decimal_text(double value);
std::string value_text(double value);
}

testing::AssertionResult have_same_bits(std::string_view left_text, std::string_view right_text, double left,
                                        double right)
{
    if (std::bit_cast<std::uint64_t>(left) == std::bit_cast<std::uint64_t>(right))
    {
        return testing::AssertionSuccess();
    }
    return testing::AssertionFailure() << left_text << " is " << detail::value_text(left) << " and " << right_text
                                       << " is " << detail::value_text(right);
}

testing::AssertionResult have_same_number(std::string_view left_text, std::string_view right_text, double left,
                                          double right)
{
    bool const are_both_nan = std::isnan(left) && std::isnan(right);
    if (are_both_nan)
    {
        return testing::AssertionSuccess();
    }
    return have_same_bits(left_text, right_text, left, right);
}

namespace detail
{
std::string decimal_text(double value)
{
    std::array<char, 64> buffer{};
    auto const converted =
        std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, std::chars_format::general, 17);
    return std::string{buffer.data(), static_cast<std::size_t>(converted.ptr - buffer.data())};
}

std::string value_text(double value)
{
    return decimal_text(value) + " (0x" + make_hex_digits(std::bit_cast<std::uint64_t>(value)) + ")";
}
}
}
