#pragma once

#include "skeleton_solver/strong_value.h"

#include <algorithm>
#include <concepts>
#include <iterator>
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

struct excluded_values_tag;
template <typename Value>
using excluded_values = strong_value<excluded_values_tag, std::span<Value const>>;

// The `values` that are not among `excluded`, in their order.
template <std::equality_comparable Value>
[[nodiscard]] std::vector<Value> find_values_outside(std::span<Value const> values, excluded_values<Value> excluded)
{
    std::vector<Value> outside;
    std::ranges::copy_if(values, std::back_inserter(outside),
                         [excluded](Value const& value) { return !contains_value(excluded.value, value); });
    return outside;
}
}
