#pragma once

#include "geometry_roles.h"
#include "ray.h"
#include "skeleton_solver/strong_value.h"

// intersection-edges.ts
namespace skeleton_solver::detail
{
enum class intersection_kind {
    converging,
    head_on,
    parallel,
    diverging,
    identical_source,
    co_linear_from_1,
    co_linear_from_2,
};

using first_ray_distance = strong_value<struct first_ray_distance_tag, double>;
using second_ray_distance = strong_value<struct second_ray_distance_tag, double>;

struct ray_intersection
{
    first_ray_distance first;
    second_ray_distance second;
    intersection_kind kind{};
};

[[nodiscard]] double lateral_offset(separation_vector separation, ray_basis basis);
[[nodiscard]] double symmetric_lateral_offset(separation_vector separation, ray_basis first, ray_basis second);
[[nodiscard]] ray_intersection intersect_rays(ray const& first, ray const& second, coaxiality_floor_length lane,
                                              sine_bar resolution);
}
