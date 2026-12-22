#pragma once

#include "frame_image.h"

#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <variant>

namespace skeleton_solver_demo
{
struct sdl_host;
}

namespace skeleton_solver_tests::detail
{
using frame_result = std::variant<frame_image, skeleton_solver_demo::source_failure>;

// The pixels of the frame last rendered, which is also written to the PNG file.
[[nodiscard]] frame_result read_frame(skeleton_solver_demo::sdl_host& host, std::string const& png_file);
}
