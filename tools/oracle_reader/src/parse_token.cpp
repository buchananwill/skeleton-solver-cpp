#include <charconv>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <skeleton_solver_oracle/parse_token.h>
#include <string_view>
#include <system_error>

namespace skeleton_solver_oracle
{
namespace detail
{
bool consume(std::string_view& text, char wanted);
std::size_t consume_digits(std::string_view& text);
bool consume_whole(std::string_view& text);
bool consume_exponent(std::string_view& text);
bool is_decimal(std::string_view token);

inline constexpr std::size_t bit_digits = 16;
}

std::optional<double> parse_number(std::string_view token)
{
    if (token == "nan")
    {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (token == "inf")
    {
        return std::numeric_limits<double>::infinity();
    }
    if (token == "-inf")
    {
        return -std::numeric_limits<double>::infinity();
    }
    if (!detail::is_decimal(token))
    {
        return std::nullopt;
    }
    double value = 0;
    auto const result = std::from_chars(token.data(), token.data() + token.size(), value);
    if (result.ec != std::errc{})
    {
        return std::nullopt;
    }
    return value;
}

std::optional<int> parse_count(std::string_view token)
{
    std::string_view rest = token;
    if (!detail::consume_whole(rest) || !rest.empty())
    {
        return std::nullopt;
    }
    int value = 0;
    auto const result = std::from_chars(token.data(), token.data() + token.size(), value);
    if (result.ec != std::errc{})
    {
        return std::nullopt;
    }
    return value;
}

std::optional<std::uint64_t> parse_bits(std::string_view token)
{
    bool const is_pattern =
        token.size() == detail::bit_digits && token.find_first_not_of("0123456789abcdef") == std::string_view::npos;
    if (!is_pattern)
    {
        return std::nullopt;
    }
    std::uint64_t value = 0;
    auto const result = std::from_chars(token.data(), token.data() + token.size(), value, 16);
    if (result.ec != std::errc{})
    {
        return std::nullopt;
    }
    return value;
}

namespace detail
{
bool consume(std::string_view& text, char wanted)
{
    if (!text.starts_with(wanted))
    {
        return false;
    }
    text.remove_prefix(1);
    return true;
}

std::size_t consume_digits(std::string_view& text)
{
    std::size_t count = 0;
    while (!text.empty() && text.front() >= '0' && text.front() <= '9')
    {
        text.remove_prefix(1);
        ++count;
    }
    return count;
}

// Digits with no leading zero, or zero alone.
bool consume_whole(std::string_view& text)
{
    bool const has_leading_zero = text.starts_with('0');
    std::size_t const digits = consume_digits(text);
    return digits == 1 || (digits > 1 && !has_leading_zero);
}

bool consume_exponent(std::string_view& text)
{
    bool const has_sign = consume(text, '+') || consume(text, '-');
    return has_sign && consume_digits(text) > 0;
}

// The finite spellings of ECMAScript's Number::toString and `-0`, where std::from_chars accepts more.
bool is_decimal(std::string_view token)
{
    consume(token, '-');
    bool const is_whole_sound = consume_whole(token);
    bool const is_fraction_sound = !consume(token, '.') || consume_digits(token) > 0;
    bool const is_exponent_sound = !consume(token, 'e') || consume_exponent(token);
    return is_whole_sound && is_fraction_sound && is_exponent_sound && token.empty();
}
}
}
