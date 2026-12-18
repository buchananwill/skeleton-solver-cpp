#pragma once

#include <string>

namespace skeleton_solver_demo
{
struct scene;

[[nodiscard]] std::string draw_svg(scene const& drawn);
}
