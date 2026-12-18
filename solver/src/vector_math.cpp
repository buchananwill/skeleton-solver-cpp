#include "fp_guard.h"

#include "vector_math.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "ray.h"
#include "segment.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"
#include "tolerances.h"

#include <cmath>

namespace skeleton_solver::detail
{
[[nodiscard]] bool are_within(double first, double second, same_point_box box); // areEqual

SKELETON_SOLVER_DEFINE_FUSION_PROBE(vector_math_avoids_fusion)

vector2 add(vector2 first, vector2 second)
{
    return vector2{.x = first.x + second.x, .y = first.y + second.y};
}

vector2 subtract(vector2 first, vector2 second)
{
    return vector2{.x = first.x - second.x, .y = first.y - second.y};
}

vector2 scale(vector2 vector, scale_factor factor)
{
    return vector2{.x = vector.x * factor.value, .y = vector.y * factor.value};
}

vector2 negate(vector2 vector)
{
    return vector2{.x = -vector.x, .y = -vector.y};
}

vector2 rotate_clockwise_90(vector2 vector)
{
    return vector2{.x = vector.y, .y = -vector.x};
}

vector2 rotate_widdershins_90(vector2 vector)
{
    return negate(rotate_clockwise_90(vector));
}

double cross(vector2 first, vector2 second)
{
    return first.x * second.y - second.x * first.y;
}

double dot(vector2 first, vector2 second)
{
    return first.x * second.x + first.y * second.y;
}

double size_of_vector(vector2 vector)
{
    return std::sqrt(vector.x * vector.x + vector.y * vector.y);
}

normalised_vector normalise_vector(vector2 vector)
{
    double const size = size_of_vector(vector);
    if (size == 0)
    {
        return normalised_vector{.direction = vector2{}, .length = vector_length{size}};
    }
    return normalised_vector{.direction = vector2{.x = vector.x / size, .y = vector.y / size},
                             .length = vector_length{size}};
}

vector2 make_basis(segment const& between)
{
    return normalise_vector(subtract(between.end.value, between.start.value)).direction;
}

vector2 make_weighted_bisected_basis(clockwise_basis clockwise, widdershins_basis negated_widdershins,
                                     clockwise_weight clockwise_speed, widdershins_weight widdershins_speed)
{
    // Each basis takes the other parent's speed.
    vector2 const added = add(scale(clockwise.value, scale_factor{widdershins_speed.value}),
                              scale(negated_widdershins.value, scale_factor{clockwise_speed.value}));
    normalised_vector const bisection = normalise_vector(added);
    if (bisection.length.value
        <= basis_sum_rounding_bound(edge_weight{widdershins_speed.value}, edge_weight{clockwise_speed.value}))
    {
        return rotate_clockwise_90(clockwise.value);
    }
    return bisection.direction;
}

vector2 position_along_ray(ray const& along, ray_distance distance)
{
    return add(along.source.value, scale(along.basis.value, scale_factor{distance.value}));
}

bool are_same_point(vector2 first, vector2 second, same_point_box box)
{
    return are_within(first.x, second.x, box) && are_within(first.y, second.y, box);
}

bool is_sine_below(vector2 first, vector2 second, sine_bar bar)
{
    return std::fabs(cross(first, second)) < bar.value * size_of_vector(first) * size_of_vector(second);
}

bool are_directions_same(vector2 first, vector2 second, sine_bar bar)
{
    return dot(first, second) > 0 && is_sine_below(first, second, bar);
}

double project_to_perpendicular(clockwise_basis clockwise, widdershins_basis widdershins, vector_length length)
{
    return cross(clockwise.value, widdershins.value) * length.value;
}

double project_from_perpendicular(clockwise_basis clockwise, widdershins_basis widdershins,
                                  perpendicular_distance perpendicular)
{
    double const sine = cross(clockwise.value, widdershins.value);
    return std::fabs(sine) <= unit_cross_product_rounding_bound ? 0 : perpendicular.value / sine;
}

bool is_offset_rate_zero(double rate)
{
    return std::fabs(rate) <= offset_rate_forward_rounding_bound;
}

bool are_within(double first, double second, same_point_box box)
{
    return std::fabs(first - second) < box.value;
}
}

#include "fp_guard_end.h"
