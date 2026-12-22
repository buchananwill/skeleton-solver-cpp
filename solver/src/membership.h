#pragma once

#include <algorithm>
#include <concepts>
#include <ranges>

namespace skeleton_solver::detail
{
template <std::ranges::input_range Range, typename Value>
    requires std::equality_comparable_with<std::ranges::range_value_t<Range>, Value>
[[nodiscard]] bool contains_value(Range const& range, Value const& value)
{
    return std::ranges::find(range, value) != std::ranges::end(range);
}
}
