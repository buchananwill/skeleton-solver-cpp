#include "hex_digits.h"

#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <string>

namespace skeleton_solver_tests
{
std::string make_hex_digits(std::uint64_t value)
{
    constexpr std::size_t digit_count = 16;
    std::array<char, digit_count> buffer{};
    std::to_chars_result const converted = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16);
    auto const written = static_cast<std::size_t>(converted.ptr - buffer.data());
    return std::string(digit_count - written, '0') + std::string{buffer.data(), written};
}
}
