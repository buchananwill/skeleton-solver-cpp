#pragma once

#include <skeleton_solver/strong_value.h>

#include <cstdint>

namespace skeleton_solver_demo
{
enum class element_class;

using element_colour = skeleton_solver::strong_value<struct element_colour_tag, std::uint32_t>; // 0xRRGGBB

enum class region_ground { plain, failed };

[[nodiscard]] element_colour get_colour(element_class drawn_as);
[[nodiscard]] element_colour get_region_colour(region_ground ground);
}
