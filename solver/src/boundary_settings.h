#pragma once

#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/winding_policy.h"

#include <optional>

namespace skeleton_solver
{
struct solve_options;

namespace detail
{
struct boundary_settings
{
    perceptual_floor_length perceptual_floor;
    noise_floor_length noise_floor;
    winding_policy winding{};
};

[[nodiscard]] perceptual_floor_length resolve_perceptual_floor(std::optional<perceptual_floor_length> given);
[[nodiscard]] bool is_valid_perceptual_floor(perceptual_floor_length floor);
[[nodiscard]] boundary_settings resolve_settings(solve_options options);
[[nodiscard]] bool has_valid_floors(boundary_settings settings);
}
}
