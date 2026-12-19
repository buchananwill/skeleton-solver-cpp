#pragma once

#include <cstddef>

namespace skeleton_solver::detail
{
// Whether `index` is at least zero and below `count`.
[[nodiscard]] bool is_index_in(int index, std::size_t count);
// Whether `count` is at least zero and at most `limit`.
[[nodiscard]] bool is_count_at_most(int count, std::size_t limit);
}
