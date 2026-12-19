#include "count_field.h"

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/number_field.h>
#include <string>
#include <string_view>
#include <system_error>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] bool did_consume(std::string_view& text, char wanted);
[[nodiscard]] std::size_t consume_digits(std::string_view& text);
[[nodiscard]] bool did_consume_whole_without_leading_zero(std::string_view& text);
[[nodiscard]] bool did_consume_exponent(std::string_view& text);
[[nodiscard]] bool is_decimal(std::string_view text);
template <typename Value>
[[nodiscard]] std::optional<Value> convert_text(std::string_view text);

inline constexpr std::size_t longest_number_text = 32;
}

std::string format_number(double value)
{
    // The standard library's spellings of a value that is not finite differ between platforms.
    if (std::isnan(value))
    {
        return "nan";
    }
    if (std::isinf(value))
    {
        return value < 0.0 ? "-inf" : "inf";
    }
    std::array<char, detail::longest_number_text> digits{};
    std::to_chars_result const written = std::to_chars(digits.data(), digits.data() + digits.size(), value);
    return std::string{digits.data(), written.ptr};
}

std::optional<double> parse_number(std::string_view text)
{
    if (text == "nan")
    {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (text == "inf")
    {
        return std::numeric_limits<double>::infinity();
    }
    if (text == "-inf")
    {
        return -std::numeric_limits<double>::infinity();
    }
    if (!detail::is_decimal(text))
    {
        return std::nullopt;
    }
    return detail::convert_text<double>(text);
}

namespace detail
{
std::optional<int> parse_count(std::string_view text)
{
    std::string_view rest = text;
    bool const is_whole = did_consume_whole_without_leading_zero(rest) && rest.empty();
    if (!is_whole)
    {
        return std::nullopt;
    }
    return convert_text<int>(text);
}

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
bool is_decimal(std::string_view text)
{
    static_cast<void>(did_consume(text, '-'));
    bool const is_whole_sound = did_consume_whole_without_leading_zero(text);
    bool const is_fraction_sound = !did_consume(text, '.') || consume_digits(text) > 0;
    bool const is_exponent_sound = !did_consume(text, 'e') || did_consume_exponent(text);
    return is_whole_sound && is_fraction_sound && is_exponent_sound && text.empty();
}

// std::from_chars over a text whose form the caller has held to the grammar; out of range is a failure.
template <typename Value>
std::optional<Value> convert_text(std::string_view text)
{
    Value value{};
    std::from_chars_result const result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc{})
    {
        return std::nullopt;
    }
    return value;
}
}
}
