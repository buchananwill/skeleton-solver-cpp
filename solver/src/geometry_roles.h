#pragma once

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

namespace skeleton_solver::detail
{
using clockwise_basis = strong_value<struct clockwise_basis_tag, vector2>;
using widdershins_basis = strong_value<struct widdershins_basis_tag, vector2>;
using separation_basis = strong_value<struct separation_basis_tag, vector2>; // unit, along a separation
using bisector_basis = strong_value<struct bisector_basis_tag, vector2>;
using wall_basis = strong_value<struct wall_basis_tag, vector2>;
using separation_vector = strong_value<struct separation_vector_tag, vector2>;
using ray_source = strong_value<struct ray_source_tag, vector2>;
using ray_basis = strong_value<struct ray_basis_tag, vector2>;
using segment_start = strong_value<struct segment_start_tag, vector2>;
using segment_end = strong_value<struct segment_end_tag, vector2>;
using scale_factor = strong_value<struct scale_factor_tag, double>;
using ray_distance = strong_value<struct ray_distance_tag, double>;
using vector_length = strong_value<struct vector_length_tag, double>;
using perpendicular_distance = strong_value<struct perpendicular_distance_tag, double>;
using segment_length = strong_value<struct segment_length_tag, double>;
using perimeter_length = strong_value<struct perimeter_length_tag, double>;
using clockwise_weight = strong_value<struct clockwise_weight_tag, double>;
using widdershins_weight = strong_value<struct widdershins_weight_tag, double>;
using edge_weight = strong_value<struct edge_weight_tag, double>;
using weight_difference = strong_value<struct weight_difference_tag, double>;
using weighted_rate_term = strong_value<struct weighted_rate_term_tag, double>;
using numerator_triple_sum = strong_value<struct numerator_triple_sum_tag, double>;
using denominator_triple_sum = strong_value<struct denominator_triple_sum_tag, double>;
using cramer_quotient = strong_value<struct cramer_quotient_tag, double>;
using cramer_determinant = strong_value<struct cramer_determinant_tag, double>;
using sine_bar = strong_value<struct sine_bar_tag, double>;
using same_point_box = strong_value<struct same_point_box_tag, double>;
using coaxiality_floor_length = strong_value<struct coaxiality_floor_length_tag, double>;
using simultaneity_window_length = strong_value<struct simultaneity_window_length_tag, double>;
}
