#pragma once

#include <algorithm>
#include <cstddef>
#include <limits>

namespace skeleton_solver_demo::detail
{
// How many of the elements from 0 an int id can name, of the `held` there are.
[[nodiscard]] inline int get_id_count(std::size_t held)
{
    return static_cast<int>((std::min)(held, static_cast<std::size_t>((std::numeric_limits<int>::max)())));
}
}
