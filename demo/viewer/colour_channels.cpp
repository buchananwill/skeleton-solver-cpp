#include "colour_channels.h"

#include <cstdint>
#include <skeleton_solver_demo/element_colour.h>

namespace skeleton_solver_demo::detail
{
std::uint8_t get_red(element_colour colour)
{
    return static_cast<std::uint8_t>((colour.value >> 16U) & 0xffU);
}

std::uint8_t get_green(element_colour colour)
{
    return static_cast<std::uint8_t>((colour.value >> 8U) & 0xffU);
}

std::uint8_t get_blue(element_colour colour)
{
    return static_cast<std::uint8_t>(colour.value & 0xffU);
}
}
