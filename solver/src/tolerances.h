#pragma once

#include "geometry_roles.h"

#include <skeleton_solver/floor_lengths.h>

#include <array>

// constants.ts, by the same names.
namespace skeleton_solver::detail
{
using matrix3_row = std::array<double, 3>;

[[nodiscard]] sine_bar compute_angular_resolution(perceptual_floor_length floor);
[[nodiscard]] coaxiality_floor_length compute_coaxiality_floor(perceptual_floor_length floor);
[[nodiscard]] simultaneity_window_length compute_simultaneity_window(perceptual_floor_length floor);
[[nodiscard]] double compute_degenerate_area_bar(perceptual_floor_length floor, perimeter_length perimeter);
[[nodiscard]] double compute_max_weight_ratio(perceptual_floor_length floor);
[[nodiscard]] sine_bar compute_min_weight_turn_sine(perceptual_floor_length floor, weight_difference difference);
[[nodiscard]] double compute_basis_sum_rounding_bound(edge_weight first, edge_weight second);
[[nodiscard]] double compute_weighted_rate_sum_rounding_bound(weighted_rate_term first_term,
                                                              weighted_rate_term second_term, edge_weight first_weight,
                                                              edge_weight second_weight);
[[nodiscard]] double compute_determinant3_triple_sum(matrix3_row row0, matrix3_row row1, matrix3_row row2);
[[nodiscard]] double compute_determinant3_rounding_bound(double triple_sum);
[[nodiscard]] double compute_cramer_quotient_rounding_bound(numerator_triple_sum numerator,
                                                            denominator_triple_sum denominator,
                                                            cramer_quotient quotient, cramer_determinant determinant);
}
