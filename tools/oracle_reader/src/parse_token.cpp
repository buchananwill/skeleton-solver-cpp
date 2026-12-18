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
[[nodiscard]] bool did_consume(std::string_view& text, char wanted);
[[nodiscard]] std::size_t consume_digits(std::string_view& text);
[[nodiscard]] bool did_consume_whole_without_leading_zero(std::string_view& text);
[[nodiscard]] bool did_consume_exponent(std::string_view& text);
[[nodiscard]] bool is_decimal(std::string_view token);
// std::from_chars over a token whose form the caller has held to the format.
template <typename Value, typename... Format>
[[nodiscard]] std::optional<Value> convert_token(std::string_view token, Format... format);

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
    return detail::convert_token<double>(token);
}

std::optional<int> parse_count(std::string_view token)
{
    std::string_view rest = token;
    bool const is_whole = detail::did_consume_whole_without_leading_zero(rest) && rest.empty();
    if (!is_whole)
    {
        return std::nullopt;
    }
    return detail::convert_token<int>(token);
}

std::optional<int> parse_integer(std::string_view token)
{
    std::string_view rest = token;
    static_cast<void>(detail::did_consume(rest, '-'));
    bool const is_whole = detail::did_consume_whole_without_leading_zero(rest) && rest.empty();
    if (!is_whole)
    {
        return std::nullopt;
    }
    return detail::convert_token<int>(token);
}

std::optional<std::uint64_t> parse_bits(std::string_view token)
{
    bool const is_pattern =
        token.size() == detail::bit_digits && token.find_first_not_of("0123456789abcdef") == std::string_view::npos;
    if (!is_pattern)
    {
        return std::nullopt;
    }
    return detail::convert_token<std::uint64_t>(token, 16);
}

namespace detail
{
bool did_consume(std::string_view& text, char wanted)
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
    std::size_t const end = text.find_first_not_of("0123456789");
    std::size_t const count = end == std::string_view::npos ? text.size() : end;
    text.remove_prefix(count);
    return count;
}

bool did_consume_whole_without_leading_zero(std::string_view& text)
{
    bool const has_leading_zero = text.starts_with('0');
    std::size_t const digits = consume_digits(text);
    return digits == 1 || (digits > 1 && !has_leading_zero);
}

bool did_consume_exponent(std::string_view& text)
{
    bool const has_sign = did_consume(text, '+') || did_consume(text, '-');
    return has_sign && consume_digits(text) > 0;
}

// The finite spellings of ECMAScript's Number::toString and `-0`, where std::from_chars accepts more.
bool is_decimal(std::string_view token)
{
    static_cast<void>(did_consume(token, '-'));
    bool const is_whole_sound = did_consume_whole_without_leading_zero(token);
    bool const is_fraction_sound = !did_consume(token, '.') || consume_digits(token) > 0;
    bool const is_exponent_sound = !did_consume(token, 'e') || did_consume_exponent(token);
    return is_whole_sound && is_fraction_sound && is_exponent_sound && token.empty();
}

template <typename Value, typename... Format>
std::optional<Value> convert_token(std::string_view token, Format... format)
{
    Value value{};
    std::from_chars_result const result = std::from_chars(token.data(), token.data() + token.size(), value, format...);
    if (result.ec != std::errc{})
    {
        return std::nullopt;
    }
    return value;
}
}
}
