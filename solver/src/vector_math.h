#pragma once

#include "geometry_roles.h"
#include "ray.h"
#include "segment.h"
#include "skeleton_solver/vector2.h"

// core-functions.ts
namespace skeleton_solver::detail
{
struct normalised_vector
{
    vector2 direction;
    vector_length length;
};

[[nodiscard]] vector2 add(vector2 first, vector2 second);         // addVectors
[[nodiscard]] vector2 subtract(vector2 first, vector2 second);    // subtractVectors: first - second
[[nodiscard]] vector2 scale(vector2 vector, scale_factor factor); // scaleVector
[[nodiscard]] vector2 negate(vector2 vector);                     // negateVector
[[nodiscard]] vector2 rotate_clockwise_90(vector2 vector);        // rotateCw90: (y, -x)
[[nodiscard]] vector2 rotate_widdershins_90(vector2 vector);      // rotateWs90: that, negated
[[nodiscard]] double cross(vector2 first, vector2 second);        // a.x * b.y - b.x * a.y
[[nodiscard]] double dot(vector2 first, vector2 second);          // a.x * b.x + a.y * b.y
[[nodiscard]] double size_of_vector(vector2 vector);              // sqrt(x * x + y * y), no hypot
[[nodiscard]] normalised_vector normalise_vector(vector2 vector); // normalize
[[nodiscard]] vector2 make_basis(segment const& between);         // makeBasis
[[nodiscard]] vector2 make_weighted_bisected_basis(clockwise_basis clockwise, widdershins_basis negated_widdershins,
                                                   clockwise_weight clockwise_speed,
                                                   widdershins_weight widdershins_speed);
[[nodiscard]] vector2 position_along_ray(ray const& along, ray_distance distance);    // findPositionAlongRay
[[nodiscard]] bool are_same_point(vector2 first, vector2 second, same_point_box box); // vectorsAreEqual
[[nodiscard]] bool is_sine_below(vector2 first, vector2 second, sine_bar bar);
[[nodiscard]] bool are_directions_same(vector2 first, vector2 second, sine_bar bar);
[[nodiscard]] double project_to_perpendicular(clockwise_basis clockwise, widdershins_basis widdershins,
                                              vector_length length);
[[nodiscard]] double project_from_perpendicular(clockwise_basis clockwise, widdershins_basis widdershins,
                                                perpendicular_distance perpendicular);
[[nodiscard]] bool is_offset_rate_zero(double rate); // offsetRateIsArithmeticZero
}
