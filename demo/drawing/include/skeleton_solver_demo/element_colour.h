#pragma once

#include <skeleton_solver/strong_value.h>

#include <cstdint>
#include <skeleton_solver_demo/element_class.h>

namespace skeleton_solver_demo
{
using element_colour = skeleton_solver::strong_value<struct element_colour_tag, std::uint32_t>; // 0xRRGGBB

enum class region_ground { plain, failed };

[[nodiscard]] element_colour get_colour(element_class drawn_as);
[[nodiscard]] element_colour get_region_colour(region_ground ground);
}
