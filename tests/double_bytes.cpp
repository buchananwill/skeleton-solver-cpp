#include "double_bytes.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace skeleton_solver_tests
{
namespace detail
{
inline constexpr std::string_view byte_digit_alphabet = "0123456789abcdef";
inline constexpr std::size_t bytes_per_number = 8;
inline constexpr std::size_t digits_per_byte = 2;
inline constexpr std::size_t bits_per_byte = 8;
inline constexpr std::size_t bits_per_digit = 4;
inline constexpr std::uint64_t digit_mask = 0xf;

[[nodiscard]] char make_digit(std::uint64_t bits, std::size_t low_bit);
[[nodiscard]] std::optional<std::uint64_t> read_digit(char digit);
}

std::string make_byte_digits(double value)
{
    auto const bits = std::bit_cast<std::uint64_t>(value);
    std::string digits;
    digits.reserve(detail::bytes_per_number * detail::digits_per_byte);
    for (std::size_t byte = 0; byte < detail::bytes_per_number; ++byte)
    {
        std::size_t const low_bit = byte * detail::bits_per_byte;
        digits.push_back(detail::make_digit(bits, low_bit + detail::bits_per_digit));
        digits.push_back(detail::make_digit(bits, low_bit));
    }
    return digits;
}

std::optional<double> read_byte_digits(std::string_view digits)
{
    if (digits.size() != detail::bytes_per_number * detail::digits_per_byte)
    {
        return std::nullopt;
    }
    std::uint64_t bits = 0;
    for (std::size_t byte = 0; byte < detail::bytes_per_number; ++byte)
    {
        std::size_t const first = byte * detail::digits_per_byte;
        std::optional<std::uint64_t> const high = detail::read_digit(digits[first]);
        std::optional<std::uint64_t> const low = detail::read_digit(digits[first + 1]);
        if (!high || !low)
        {
            return std::nullopt;
        }
        bits |= ((*high << detail::bits_per_digit) | *low) << (byte * detail::bits_per_byte);
    }
    return std::bit_cast<double>(bits);
}

namespace detail
{
char make_digit(std::uint64_t bits, std::size_t low_bit)
{
    return byte_digit_alphabet[static_cast<std::size_t>((bits >> low_bit) & digit_mask)];
}

std::optional<std::uint64_t> read_digit(char digit)
{
    std::size_t const found = byte_digit_alphabet.find(digit);
    if (found == std::string_view::npos)
    {
        return std::nullopt;
    }
    return static_cast<std::uint64_t>(found);
}
}
}
