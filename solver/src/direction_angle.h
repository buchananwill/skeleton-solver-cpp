#pragma once

#include "skeleton_solver/strong_value.h"

namespace skeleton_solver
{
struct vector2;

namespace detail
{
using direction_angle = strong_value<struct direction_angle_tag, double>; // radians, in [-pi, pi], as Math.atan2's

[[nodiscard]] direction_angle compute_direction_angle(vector2 direction); // Math.atan2(direction.y, direction.x)
}
}
