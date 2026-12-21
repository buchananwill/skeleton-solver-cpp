#pragma once

#include <skeleton_solver/strong_value.h>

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

namespace skeleton_solver
{
enum class causality_oracle;
enum class diagnostic_kind;
enum class refusal_kind;
struct vector2;
}

namespace skeleton_solver_oracle::detail
{
// Where two values differ, as a line names it.
using difference_place = skeleton_solver::strong_value<struct difference_place_tag, std::string>;
// What the places of a sequence's elements start with, before their index.
using element_prefix = skeleton_solver::strong_value<struct element_prefix_tag, std::string>;

[[nodiscard]] difference_place name_field(difference_place const& place, std::string_view name);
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
void record_difference(std::vector<std::string>& differences, difference_place const& place, std::string const& actual,
                       std::string const& expected);

[[nodiscard]] inline bool is_same_value(double actual, double expected)
{
    bool const are_both_nan = std::isnan(actual) && std::isnan(expected);
    return are_both_nan || std::bit_cast<std::uint64_t>(actual) == std::bit_cast<std::uint64_t>(expected);
}

template <typename Value>
    requires std::integral<Value> || std::is_enum_v<Value>
[[nodiscard]] bool is_same_value(Value actual, Value expected)
{
    return actual == expected;
}

template <typename Tag, typename Value>
[[nodiscard]] bool is_same_value(skeleton_solver::strong_value<Tag, Value> actual,
                                 skeleton_solver::strong_value<Tag, Value> expected)
{
    return is_same_value(actual.value, expected.value);
}

template <typename Tag, typename Value>
[[nodiscard]] std::string describe(skeleton_solver::strong_value<Tag, Value> value)
{
    return describe(value.value);
}

template <typename Value>
void compare_value(std::vector<std::string>& differences, difference_place const& place, Value actual, Value expected)
{
    if (!is_same_value(actual, expected))
    {
        record_difference(differences, place, describe(actual), describe(expected));
    }
}

// A value that is present in one and absent in the other is one difference, and two present ones are compared.
template <typename Value>
void compare_value(std::vector<std::string>& differences, difference_place const& place, std::optional<Value> actual,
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

void compare_points(std::vector<std::string>& differences, difference_place const& place,
                    skeleton_solver::vector2 actual, skeleton_solver::vector2 expected);

struct sequence_places
{
    difference_place counted; // where the counts are compared
    element_prefix elements;
};

// The counts are compared, and then each pair the two sequences share.
template <auto CompareElement, typename Element>
void compare_pairs(std::vector<std::string>& differences, sequence_places const& places,
                   std::vector<Element> const& actual, std::vector<Element> const& expected)
{
    compare_value(differences, name_field(places.counted, "count"), actual.size(), expected.size());
    std::size_t const shared = (std::min)(actual.size(), expected.size());
    for (std::size_t at = 0; at < shared; ++at)
    {
        CompareElement(differences, name_field(difference_place{places.elements.value}, std::to_string(at)), actual[at],
                       expected[at]);
    }
}

template <typename Value>
void compare_element(std::vector<std::string>& differences, difference_place const& place, Value actual, Value expected)
{
    compare_value(differences, place, actual, expected);
}

template <typename Value>
void compare_values(std::vector<std::string>& differences, difference_place const& place,
                    std::vector<Value> const& actual, std::vector<Value> const& expected)
{
    compare_pairs<compare_element<Value>>(
        differences, {.counted = place, .elements = element_prefix{name_field(place, "item").value}}, actual, expected);
}

template <auto CompareElement, typename Element>
void compare_each(std::vector<std::string>& differences, difference_place const& kind_place,
                  std::vector<Element> const& actual, std::vector<Element> const& expected)
{
    compare_pairs<CompareElement>(differences, {.counted = kind_place, .elements = element_prefix{kind_place.value}},
                                  actual, expected);
}
}
