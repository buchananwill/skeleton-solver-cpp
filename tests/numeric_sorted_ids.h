#pragma once

#include "stable_sort.h"

#include <cstddef>
#include <numeric>
#include <span>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] inline std::vector<std::size_t> make_ids(std::size_t count)
{
    std::vector<std::size_t> ids(count);
    std::iota(ids.begin(), ids.end(), std::size_t{0});
    return ids;
}

// The positions that `count` items had, in the order `precedes` puts them.
template <typename Precedes>
[[nodiscard]] std::vector<std::size_t> sort_ids(std::size_t count, Precedes const& precedes)
{
    std::vector<std::size_t> ids = make_ids(count);
    skeleton_solver::detail::sort_stably(std::span<std::size_t>{ids}, precedes);
    return ids;
}
}
