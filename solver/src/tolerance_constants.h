#pragma once

#include "geometry_roles.h"

#include <bit>
#include <cstdint>

// Each is named as in constants.ts unless it says otherwise.
namespace skeleton_solver::detail
{
inline constexpr double double_epsilon = 0x1p-52; // Number.EPSILON
inline constexpr double unit_roundoff = 0x1p-53;
inline constexpr double pi = 0x1.921fb54442d18p+1;                       // Math.PI
inline constexpr double square_root_of_two = 0x1.6a09e667f3bcdp+0;       // Math.SQRT2
inline constexpr double smallest_normal_double = 0x1p-1022;              // normalisation.ts
inline constexpr double largest_finite_double = 0x1.fffffffffffffp+1023; // Number.MAX_VALUE
inline constexpr double positive_infinity = std::bit_cast<double>(std::uint64_t{0x7ff0000000000000}); // Infinity
// The NaN that a helper makes, where the platform's own may carry other bits.
inline constexpr double quiet_nan = std::bit_cast<double>(std::uint64_t{0x7ff8000000000000});
inline constexpr double cross_product_rounding_units = 2;
inline constexpr double determinant3_rounding_units = 5;
inline constexpr double arrival_moment_ulps = 64;
inline constexpr double flat_stretch_bar_floors = 4;
inline constexpr double unit_cross_product_rounding_bound = 0x1p-52;  // 2u
inline constexpr double offset_rate_forward_rounding_bound = 0x1p-50; // 8u
inline constexpr double default_perceptual_floor = 1e-6;              // canonicalisation.ts SKELETON_NOISE_FLOOR
inline constexpr double held_simultaneity_window = 1e-8;
inline constexpr same_point_box arithmetic_same_point_box{1e-8};
inline constexpr sine_bar point_on_ray_sine_bar{1e-8};
inline constexpr sine_bar zero_rate_sine_bar{1e-8};
}
