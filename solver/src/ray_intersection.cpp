#include "fp_guard.h"

#include "ray_intersection.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "number_semantics.h"
#include "ray.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <cmath>

namespace skeleton_solver::detail
{
using ray_normal = strong_value<struct ray_normal_tag, vector2>;

// From the first ray's source to the second's.
struct ray_gap
{
    separation_vector separation;
    normalised_vector towards;
};

[[nodiscard]] bool source_lies_ahead(separation_vector separation, ray_basis first, ray_basis second,
                                     coaxiality_floor_length lane);
[[nodiscard]] ray_intersection make_unmet(intersection_kind kind);
[[nodiscard]] ray_intersection intersect_codirected_rays(ray_gap gap, ray_basis first, ray_basis second,
                                                         coaxiality_floor_length lane);
[[nodiscard]] ray_intersection intersect_opposed_rays(ray_gap gap, ray_basis first, ray_basis second,
                                                      coaxiality_floor_length lane);
// The distances come back in the order of the arguments.
[[nodiscard]] ray_intersection intersect_crossing_rays(ray_gap gap, ray_basis first, ray_basis second);
// How far along `along` the ray that `normal` is normal to lies.
[[nodiscard]] double compute_units_to_ray(vector_length length, separation_basis towards, ray_normal normal,
                                          ray_basis along);
[[nodiscard]] ray_intersection exchange_distances(ray_intersection met);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(ray_intersection_avoids_fusion)

double compute_lateral_offset(separation_vector separation, ray_basis basis)
{
    double const basis_length = size_of_vector(basis.value);
    if (basis_length == 0)
    {
        return positive_infinity;
    }
    return std::fabs(cross(separation.value, basis.value)) / basis_length;
}

double compute_symmetric_lateral_offset(separation_vector separation, ray_basis first, ray_basis second)
{
    return maximum(compute_lateral_offset(separation, first), compute_lateral_offset(separation, second));
}

ray_intersection intersect_rays(ray first, ray second, coaxiality_floor_length lane, sine_bar resolution)
{
    double const winding = cross(first.basis.value, second.basis.value);
    // The two tests are not each other's negation: a NaN winding exchanges the rays and not the distances.
    bool const keeps_rays = winding >= 0;
    bool const exchanges_distances = winding < 0;
    ray const ordered_first = keeps_rays ? first : second;
    ray const ordered_second = keeps_rays ? second : first;

    vector2 const separation = subtract(ordered_second.source.value, ordered_first.source.value);
    ray_gap const gap{.separation = separation_vector{separation}, .towards = normalise_vector(separation)};
    if (gap.towards.length.value == 0)
    {
        return make_unmet(intersection_kind::identical_source);
    }
    double const basis_dot = dot(ordered_first.basis.value, ordered_second.basis.value);
    if (!is_sine_below(ordered_first.basis.value, ordered_second.basis.value, resolution))
    {
        ray_intersection const met = intersect_crossing_rays(gap, ordered_first.basis, ordered_second.basis);
        return exchanges_distances ? exchange_distances(met) : met;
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
    return forward > 0 && compute_symmetric_lateral_offset(separation, first, second) < lane.value;
}

ray_intersection make_unmet(intersection_kind kind)
{
    return ray_intersection{
        .first = first_ray_distance{positive_infinity}, .second = second_ray_distance{positive_infinity}, .kind = kind};
}

ray_intersection intersect_codirected_rays(ray_gap gap, ray_basis first, ray_basis second, coaxiality_floor_length lane)
{
    double const lateral = compute_symmetric_lateral_offset(gap.separation, first, second);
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

ray_intersection intersect_opposed_rays(ray_gap gap, ray_basis first, ray_basis second, coaxiality_floor_length lane)
{
    if (source_lies_ahead(gap.separation, first, second, lane))
    {
        return ray_intersection{.first = first_ray_distance{gap.towards.length.value},
                                .second = second_ray_distance{gap.towards.length.value},
                                .kind = intersection_kind::head_on};
    }
    return make_unmet(intersection_kind::parallel);
}

ray_intersection intersect_crossing_rays(ray_gap gap, ray_basis first, ray_basis second)
{
    separation_basis const towards_second{gap.towards.direction};
    separation_basis const towards_first{negate(gap.towards.direction)};

    double const first_units =
        compute_units_to_ray(gap.towards.length, towards_second, ray_normal{rotate_clockwise_90(second.value)}, first);
    double const second_units =
        compute_units_to_ray(gap.towards.length, towards_first, ray_normal{rotate_widdershins_90(first.value)}, second);

    bool const is_converging = first_units > 0 && second_units > 0;
    return ray_intersection{.first = first_ray_distance{first_units},
                            .second = second_ray_distance{second_units},
                            .kind = is_converging ? intersection_kind::converging : intersection_kind::diverging};
}

double compute_units_to_ray(vector_length length, separation_basis towards, ray_normal normal, ray_basis along)
{
    return length.value * dot(towards.value, normal.value) / dot(normal.value, along.value);
}

ray_intersection exchange_distances(ray_intersection met)
{
    return ray_intersection{.first = first_ray_distance{met.second.value},
                            .second = second_ray_distance{met.first.value},
                            .kind = met.kind};
}
}

#include "fp_guard_end.h"
