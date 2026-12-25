#include "colour_channels.h"

#include <cmath>
#include <cstdint>
#include <imgui.h>
#include <skeleton_solver_demo/canvas_drawing.h>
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

ImU32 make_paint(element_colour colour, emphasis drawn_with)
{
    double const opacity = drawn_with == emphasis::dimmed ? dimmed_opacity.value : 1;
    return ImU32{
        ImColor{get_red(colour), get_green(colour), get_blue(colour), static_cast<int>(std::lround(opacity * 255))}};
}
}
