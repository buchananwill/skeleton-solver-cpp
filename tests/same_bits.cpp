#include "same_bits.h"

#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace skeleton_solver_tests
{
namespace detail
{
std::string decimal_text(double value);
std::string bits_text(double value);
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

namespace detail
{
std::string decimal_text(double value)
{
    std::array<char, 64> buffer{};
    auto const converted =
        std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, std::chars_format::general, 17);
    return std::string{buffer.data(), static_cast<std::size_t>(converted.ptr - buffer.data())};
}

std::string bits_text(double value)
{
    constexpr std::size_t digit_count = 16;
    std::array<char, digit_count> buffer{};
    auto const converted =
        std::to_chars(buffer.data(), buffer.data() + buffer.size(), std::bit_cast<std::uint64_t>(value), 16);
    auto const written = static_cast<std::size_t>(converted.ptr - buffer.data());
    return "0x" + std::string(digit_count - written, '0') + std::string{buffer.data(), written};
}

std::string value_text(double value)
{
    return decimal_text(value) + " (" + bits_text(value) + ")";
}
}
}
