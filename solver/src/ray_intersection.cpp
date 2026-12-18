#include "fp_guard.h"

#include "ray_intersection.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "number_semantics.h"
#include "ray.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <cmath>

namespace skeleton_solver::detail
{
// From the first ray's source to the second's.
struct ray_gap
{
    separation_vector separation;
    normalised_vector towards;
};

[[nodiscard]] bool source_lies_ahead(separation_vector separation, ray_basis first, ray_basis second,
                                     coaxiality_floor_length lane);
[[nodiscard]] ray_intersection make_unmet(intersection_kind kind);
[[nodiscard]] ray_intersection intersect_codirected_rays(ray_gap const& gap, ray_basis first, ray_basis second,
                                                         coaxiality_floor_length lane);
[[nodiscard]] ray_intersection intersect_opposed_rays(ray_gap const& gap, ray_basis first, ray_basis second,
                                                      coaxiality_floor_length lane);
// The distances come back in the caller's order, which the winding of the caller's rays gives.
[[nodiscard]] ray_intersection intersect_crossing_rays(ray_gap const& gap, ray_basis first, ray_basis second,
                                                       double winding);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(ray_intersection_avoids_fusion)

double lateral_offset(separation_vector separation, ray_basis basis)
{
    double const basis_length = size_of_vector(basis.value);
    if (basis_length == 0)
    {
        return positive_infinity;
    }
    return std::fabs(cross(separation.value, basis.value)) / basis_length;
}

double symmetric_lateral_offset(separation_vector separation, ray_basis first, ray_basis second)
{
    return maximum(lateral_offset(separation, first), lateral_offset(separation, second));
}

ray_intersection intersect_rays(ray const& first, ray const& second, coaxiality_floor_length lane, sine_bar resolution)
{
    double const winding = cross(first.basis.value, second.basis.value);
    // Not the negation of the later swap test: a NaN winding exchanges the rays and not the distances.
    ray const& ordered_first = winding >= 0 ? first : second;
    ray const& ordered_second = winding >= 0 ? second : first;

    vector2 const separation = subtract(ordered_second.source.value, ordered_first.source.value);
    ray_gap const gap{.separation = separation_vector{separation}, .towards = normalise_vector(separation)};
    if (gap.towards.length.value == 0)
    {
        return make_unmet(intersection_kind::identical_source);
    }
    double const basis_dot = dot(ordered_first.basis.value, ordered_second.basis.value);
    if (!is_sine_below(ordered_first.basis.value, ordered_second.basis.value, resolution))
    {
        return intersect_crossing_rays(gap, ordered_first.basis, ordered_second.basis, winding);
    }
    if (basis_dot > 0)
    {
        return intersect_codirected_rays(gap, ordered_first.basis, ordered_second.basis, lane);
    }
    return intersect_opposed_rays(gap, ordered_first.basis, ordered_second.basis, lane);
}

bool source_lies_ahead(separation_vector separation, ray_basis first, ray_basis second, coaxiality_floor_length lane)
{
    double const forward = dot(separation.value, first.value);
    return forward > 0 && symmetric_lateral_offset(separation, first, second) < lane.value;
}

ray_intersection make_unmet(intersection_kind kind)
{
    return ray_intersection{
        .first = first_ray_distance{positive_infinity}, .second = second_ray_distance{positive_infinity}, .kind = kind};
}

ray_intersection intersect_codirected_rays(ray_gap const& gap, ray_basis first, ray_basis second,
                                           coaxiality_floor_length lane)
{
    double const lateral = symmetric_lateral_offset(gap.separation, first, second);
    if (lateral < lane.value)
    {
        if (dot(gap.separation.value, first.value) > 0)
        {
            return ray_intersection{.first = first_ray_distance{gap.towards.length.value},
                                    .second = second_ray_distance{0},
                                    .kind = intersection_kind::co_linear_from_1};
        }
        if (dot(gap.separation.value, negate(second.value)) > 0)
        {
            return ray_intersection{.first = first_ray_distance{0},
                                    .second = second_ray_distance{gap.towards.length.value},
                                    .kind = intersection_kind::co_linear_from_2};
        }
    }
    return make_unmet(intersection_kind::parallel);
}

ray_intersection intersect_opposed_rays(ray_gap const& gap, ray_basis first, ray_basis second,
                                        coaxiality_floor_length lane)
{
    if (source_lies_ahead(gap.separation, first, second, lane))
    {
        return ray_intersection{.first = first_ray_distance{gap.towards.length.value},
                                .second = second_ray_distance{gap.towards.length.value},
                                .kind = intersection_kind::head_on};
    }
    return make_unmet(intersection_kind::parallel);
}

ray_intersection intersect_crossing_rays(ray_gap const& gap, ray_basis first, ray_basis second, double winding)
{
    vector2 const towards_first = negate(gap.towards.direction);

    vector2 const second_rotated = rotate_clockwise_90(second.value);
    double const first_units =
        gap.towards.length.value * dot(gap.towards.direction, second_rotated) / dot(second_rotated, first.value);

    vector2 const first_rotated = rotate_widdershins_90(first.value);
    double const second_units =
        gap.towards.length.value * dot(towards_first, first_rotated) / dot(first_rotated, second.value);

    double const callers_first = winding < 0 ? second_units : first_units;
    double const callers_second = winding < 0 ? first_units : second_units;
    bool const is_converging = callers_first > 0 && callers_second > 0;
    return ray_intersection{.first = first_ray_distance{callers_first},
                            .second = second_ray_distance{callers_second},
                            .kind = is_converging ? intersection_kind::converging : intersection_kind::diverging};
}
}

#include "fp_guard_end.h"
