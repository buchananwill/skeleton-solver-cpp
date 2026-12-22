#pragma once

#include <cstdint>
#include <skeleton_solver_demo/element_colour.h>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::uint8_t get_red(element_colour colour);
[[nodiscard]] std::uint8_t get_green(element_colour colour);
[[nodiscard]] std::uint8_t get_blue(element_colour colour);
}
