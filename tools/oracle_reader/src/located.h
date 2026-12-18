#pragma once

#include <skeleton_solver/strong_value.h>

#include <algorithm>
#include <iterator>
#include <vector>

namespace skeleton_solver_oracle::detail
{
using source_line = skeleton_solver::strong_value<struct source_line_tag, int>;

// A value with the line it was read from, for a check that can only be made later.
template <typename Value>
struct located
{
    Value value{};
    source_line line{};
};

template <typename Value>
[[nodiscard]] std::vector<Value> copy_values(std::vector<located<Value>> const& records)
{
    std::vector<Value> values;
    std::ranges::transform(records, std::back_inserter(values), &located<Value>::value);
    return values;
}
}
