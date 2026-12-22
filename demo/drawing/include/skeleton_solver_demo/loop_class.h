#pragma once

#include <cstddef>

namespace skeleton_solver_demo
{
enum class element_class;

// The class of the edges of the loop at this place of the input, the outline being the first.
[[nodiscard]] element_class get_loop_class(std::size_t place);
}
