#pragma once

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace skeleton_solver_oracle::detail
{
// `place` and then `name` or an indexed `kind`, which is how every line names where two values differ.
[[nodiscard]] std::string name_field(std::string const& place, std::string_view name);
[[nodiscard]] std::string name_element(std::string const& place, std::string_view kind, std::size_t at);
[[nodiscard]] std::string describe(double value);
[[nodiscard]] std::string describe(std::integral auto value)
{
    return std::to_string(value);
}
// The word the oracle's files spell the kind with.
[[nodiscard]] std::string describe(skeleton_solver::diagnostic_kind kind);
[[nodiscard]] std::string describe(skeleton_solver::refusal_kind kind);
[[nodiscard]] std::string describe(skeleton_solver::causality_oracle oracle);
// Each difference is one line of `differences`.
void record_difference(std::vector<std::string>& differences, std::string const& place, std::string const& actual,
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

template <typename Enum>
    requires std::is_enum_v<Enum>
[[nodiscard]] bool is_same_value(Enum actual, Enum expected)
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
void compare_value(std::vector<std::string>& differences, std::string const& place, Value actual, Value expected)
{
    if (!is_same_value(actual, expected))
    {
        record_difference(differences, place, describe(actual), describe(expected));
    }
}

// A value that is present in one and absent in the other is one difference, and two present ones are compared.
template <typename Value>
void compare_value(std::vector<std::string>& differences, std::string const& place, std::optional<Value> actual,
                   std::optional<Value> expected)
{
    if (actual.has_value() != expected.has_value())
    {
        record_difference(differences, place, actual ? describe(*actual) : "-", expected ? describe(*expected) : "-");
        return;
    }
    if (actual)
    {
        compare_value(differences, place, *actual, *expected);
    }
}

void compare_points(std::vector<std::string>& differences, std::string const& place, skeleton_solver::vector2 actual,
                    skeleton_solver::vector2 expected);

// Whole sequences of the same kind of element are compared by their sizes and then one by one up to the shorter.
template <typename Value>
void compare_values(std::vector<std::string>& differences, std::string const& place, std::vector<Value> const& actual,
                    std::vector<Value> const& expected)
{
    compare_value(differences, name_field(place, "count"), actual.size(), expected.size());
    std::size_t const shared = (std::min)(actual.size(), expected.size());
    for (std::size_t at = 0; at < shared; ++at)
    {
        compare_value(differences, name_element(place, "item", at), actual[at], expected[at]);
    }
}

// The counts of two sequences of `kind`, and then each pair of elements they share by `compare_element`, which is
// called with the differences, the element's place and the two elements.
template <typename Element, typename CompareElement>
void compare_each(std::vector<std::string>& differences, std::string const& place, std::string_view kind,
                  std::vector<Element> const& actual, std::vector<Element> const& expected,
                  CompareElement compare_element)
{
    compare_value(differences, name_field(place, std::string{kind} + " count"), actual.size(), expected.size());
    std::size_t const shared = (std::min)(actual.size(), expected.size());
    for (std::size_t at = 0; at < shared; ++at)
    {
        compare_element(differences, name_element(place, kind, at), actual[at], expected[at]);
    }
}
}
