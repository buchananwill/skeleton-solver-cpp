#pragma once

#include "floor_lengths.h"
#include "hole.h"
#include "winding_policy.h"

#include <optional>
#include <span>

namespace skeleton_solver
{
struct solve_options
{
    std::span<double const> weights; // the outline's; empty: all ones
    std::span<hole const> holes;
    std::optional<perceptual_floor_length> perceptual_floor;
    std::optional<noise_floor_length> noise_floor;
    winding_policy winding{winding_policy::normalise};
};
}
