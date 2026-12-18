#pragma once

#include <cstddef>

namespace skeleton_solver::detail
{
[[nodiscard]] inline std::size_t get_previous_index(std::size_t index, std::size_t count) // around a ring
{
    return (index + count - 1) % count;
}
}
