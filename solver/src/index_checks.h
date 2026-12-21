#pragma once

#include <cstddef>

namespace skeleton_solver::detail
{
[[nodiscard]] bool is_index_in(int index, std::size_t count);
[[nodiscard]] bool is_count_at_most(int count, std::size_t limit);
}
