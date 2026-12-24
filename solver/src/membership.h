#pragma once

#include <algorithm>
#include <concepts>
#include <ranges>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
template <std::ranges::input_range Range, typename Value>
    requires std::equality_comparable_with<std::ranges::range_value_t<Range>, Value>
[[nodiscard]] bool contains_value(Range const& range, Value const& value)
{
    return std::ranges::find(range, value) != std::ranges::end(range);
}

// Keeps `values` distinct in first-appearance order, as a JavaScript Set fed in that order would.
template <std::equality_comparable Value>
void append_if_absent(std::vector<Value>& values, Value value)
{
    if (!contains_value(values, value))
    {
        values.push_back(value);
    }
}

// The predicate a standard algorithm takes to ask whether an element is one of `members`.
template <std::equality_comparable Value>
struct is_member_of
{
    std::span<Value const> members;

    [[nodiscard]] bool operator()(Value const& value) const
    {
        return contains_value(members, value);
    }
};
}
