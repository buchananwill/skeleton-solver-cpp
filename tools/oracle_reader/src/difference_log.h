#pragma once

#include <skeleton_solver/strong_value.h>

#include <bit>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle::detail
{
struct difference_log
{
    std::vector<std::string> lines;
};

// `place` and then `name` or an indexed `kind`, which is how every line names where two values differ.
[[nodiscard]] std::string name_field(std::string const& place, std::string_view name);
[[nodiscard]] std::string name_element(std::string const& place, std::string_view kind, std::size_t at);
[[nodiscard]] std::string describe(double value);
[[nodiscard]] std::string describe(std::integral auto value)
{
    return std::to_string(value);
}
void record_difference(difference_log& log, std::string const& place, std::string const& actual,
                       std::string const& expected);

[[nodiscard]] inline bool is_same_value(double actual, double expected)
{
    bool const are_both_nan = std::isnan(actual) && std::isnan(expected);
    return are_both_nan || std::bit_cast<std::uint64_t>(actual) == std::bit_cast<std::uint64_t>(expected);
}

[[nodiscard]] bool is_same_value(std::integral auto actual, std::integral auto expected)
{
    return actual == expected;
}

template <typename Tag, typename Value>
[[nodiscard]] bool is_same_value(skeleton_solver::strong_value<Tag, Value> const& actual,
                                 skeleton_solver::strong_value<Tag, Value> const& expected)
{
    return is_same_value(actual.value, expected.value);
}

template <typename Tag, typename Value>
[[nodiscard]] std::string describe(skeleton_solver::strong_value<Tag, Value> const& value)
{
    return describe(value.value);
}

template <typename Value>
void compare_value(difference_log& log, std::string const& place, Value actual, Value expected)
{
    if (!is_same_value(actual, expected))
    {
        record_difference(log, place, describe(actual), describe(expected));
    }
}

// A value that is present in one and absent in the other is one difference, and two present ones are compared.
template <typename Value>
void compare_value(difference_log& log, std::string const& place, std::optional<Value> actual,
                   std::optional<Value> expected)
{
    if (actual.has_value() != expected.has_value())
    {
        record_difference(log, place, actual ? describe(*actual) : "-", expected ? describe(*expected) : "-");
        return;
    }
    if (actual)
    {
        compare_value(log, place, *actual, *expected);
    }
}

// Whole sequences of the same kind of element are compared by their sizes and then one by one up to the shorter.
template <typename Value>
void compare_values(difference_log& log, std::string const& place, std::vector<Value> const& actual,
                    std::vector<Value> const& expected)
{
    compare_value(log, name_field(place, "count"), actual.size(), expected.size());
    for (std::size_t at = 0; at < actual.size() && at < expected.size(); ++at)
    {
        compare_value(log, name_element(place, "item", at), actual[at], expected[at]);
    }
}
}
