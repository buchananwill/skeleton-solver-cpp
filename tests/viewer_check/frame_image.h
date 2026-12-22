#pragma once

#include <cstdint>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct frame_image
{
    int width{};
    std::vector<std::uint32_t> pixels; // 0xAARRGGBB of each, row by row

    bool operator==(frame_image const&) const = default;
};
}
