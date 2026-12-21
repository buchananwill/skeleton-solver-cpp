#pragma once

#include <charconv>
#include <cstddef>
#include <optional>
#include <string_view>
#include <system_error>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::size_t consume_digits(std::string_view& text);
// Takes the leading whole digits without a leading zero, which is a count's form and the start of a number's.
[[nodiscard]] bool did_consume_whole_without_leading_zero(std::string_view& text);

// std::from_chars over a text whose form the caller has held to the grammar, out of range being a failure; a copy of
// convert_token in the oracle reader's parse_token.cpp, as this library links core alone.
template <typename Value>
[[nodiscard]] std::optional<Value> convert_text(std::string_view text)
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
