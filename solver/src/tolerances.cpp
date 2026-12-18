#include "fp_guard.h"

#include "tolerances.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "number_semantics.h"
#include "skeleton_solver/floor_lengths.h"
#include "tolerance_constants.h"

#include <cmath>

namespace skeleton_solver::detail
{
// The two halves of angularResolution.
[[nodiscard]] double perceptual_bound(perceptual_floor_length floor);
[[nodiscard]] double conditioning_bound(perceptual_floor_length floor);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(tolerances_avoids_fusion)

sine_bar angular_resolution(perceptual_floor_length floor)
{
    return sine_bar{maximum(perceptual_bound(floor), conditioning_bound(floor))};
}

coaxiality_floor_length coaxiality_floor(perceptual_floor_length floor)
{
    return coaxiality_floor_length{floor.value};
}

simultaneity_window_length simultaneity_window(perceptual_floor_length floor)
{
    return simultaneity_window_length{floor.value};
}

double degenerate_area_bar(perceptual_floor_length floor, perimeter_length perimeter)
{
    return floor.value * perimeter.value / 2;
}

double max_weight_ratio(perceptual_floor_length floor)
{
    return floor.value / (arrival_moment_ulps * square_root_of_two * unit_roundoff);
}

sine_bar min_weight_turn_sine(perceptual_floor_length floor, weight_difference difference)
{
    return sine_bar{std::sqrt(square_root_of_two * unit_roundoff * difference.value / floor.value)};
}

double basis_sum_rounding_bound(edge_weight first, edge_weight second)
{
    return cross_product_rounding_units * unit_roundoff * (first.value + second.value);
}

double weighted_rate_sum_rounding_bound(weighted_rate_term first_term, weighted_rate_term second_term,
                                        edge_weight first_weight, edge_weight second_weight)
{
    return cross_product_rounding_units * unit_roundoff * (first_weight.value + second_weight.value)
           + 2 * unit_roundoff * (std::fabs(first_term.value) + std::fabs(second_term.value));
}

double determinant3_triple_sum(matrix3_row const& row0, matrix3_row const& row1, matrix3_row const& row2)
{
    return std::fabs(row0[0]) * (std::fabs(row1[1] * row2[2]) + std::fabs(row1[2] * row2[1]))
           + std::fabs(row0[1]) * (std::fabs(row1[0] * row2[2]) + std::fabs(row1[2] * row2[0]))
           + std::fabs(row0[2]) * (std::fabs(row1[0] * row2[1]) + std::fabs(row1[1] * row2[0]));
}

double determinant3_rounding_bound(double triple_sum)
{
    return determinant3_rounding_units * unit_roundoff * triple_sum;
}

double cramer_quotient_rounding_bound(numerator_triple_sum numerator, denominator_triple_sum denominator,
                                      cramer_quotient quotient, cramer_determinant determinant)
{
    return (determinant3_rounding_bound(numerator.value)
            + std::fabs(quotient.value) * determinant3_rounding_bound(denominator.value))
               / std::fabs(determinant.value)
           + unit_roundoff * std::fabs(quotient.value);
}

double perceptual_bound(perceptual_floor_length floor)
{
    return square_root_of_two * floor.value;
}

double conditioning_bound(perceptual_floor_length floor)
{
    return std::sqrt(cross_product_rounding_units * square_root_of_two * unit_roundoff / floor.value);
}
}

#include "fp_guard_end.h"
