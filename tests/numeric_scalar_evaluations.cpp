#include "binary_exponent.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "number_semantics.h"
#include "numeric_adapters.h"
#include "numeric_answers.h"
#include "numeric_evaluations.h"
#include "token_reader.h"
#include "tolerance_constants.h"
#include "tolerances.h"

#include <skeleton_solver/floor_lengths.h>

#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] evaluation_table make_semantics_evaluations();
[[nodiscard]] evaluation_table make_tolerance_evaluations();
[[nodiscard]] evaluation_table make_bound_evaluations();
[[nodiscard]] evaluation_table make_constant_evaluations();
[[nodiscard]] answers evaluate_nearest_exponent(token_reader& inputs);
[[nodiscard]] answers evaluate_power_of_two(token_reader& inputs);
[[nodiscard]] answers evaluate_degenerate_area_bar(token_reader& inputs);
[[nodiscard]] answers evaluate_min_weight_turn_sine(token_reader& inputs);
[[nodiscard]] answers evaluate_basis_sum_bound(token_reader& inputs);
[[nodiscard]] answers evaluate_weighted_rate_sum_bound(token_reader& inputs);
[[nodiscard]] answers evaluate_determinant3_triple_sum(token_reader& inputs);
[[nodiscard]] answers evaluate_cramer_quotient_bound(token_reader& inputs);

evaluation_table make_scalar_evaluations()
{
    evaluation_table table = make_semantics_evaluations();
    table.merge(make_tolerance_evaluations());
    table.merge(make_bound_evaluations());
    table.merge(make_constant_evaluations());
    return table;
}

evaluation_table make_semantics_evaluations()
{
    return evaluation_table{
        {"is_nan", of_number(numeric::is_nan)},
        {"is_finite", of_number(numeric::is_finite)},
        {"is_truthy", of_number(numeric::is_truthy)},
        {"minimum", of_two_numbers(numeric::minimum)},
        {"maximum", of_two_numbers(numeric::maximum)},
        {"minimum_of", of_list(numeric::minimum_of)},
        {"maximum_of", of_list(numeric::maximum_of)},
        {"hypotenuse", of_two_numbers(numeric::compute_hypotenuse_slow)},
        {"nearest_exponent", evaluate_nearest_exponent},
        {"power_of_two", evaluate_power_of_two},
    };
}

evaluation_table make_tolerance_evaluations()
{
    return evaluation_table{
        {"angular_resolution", of_floor(numeric::compute_angular_resolution)},
        {"coaxiality_floor", of_floor(numeric::compute_coaxiality_floor)},
        {"simultaneity_window", of_floor(numeric::compute_simultaneity_window)},
        {"degenerate_area_bar", evaluate_degenerate_area_bar},
        {"max_weight_ratio", of_floor(numeric::compute_max_weight_ratio)},
        {"min_weight_turn_sine", evaluate_min_weight_turn_sine},
    };
}

evaluation_table make_bound_evaluations()
{
    return evaluation_table{
        {"basis_sum_rounding_bound", evaluate_basis_sum_bound},
        {"weighted_rate_sum_rounding_bound", evaluate_weighted_rate_sum_bound},
        {"determinant3_triple_sum", evaluate_determinant3_triple_sum},
        {"determinant3_rounding_bound", of_number(numeric::compute_determinant3_rounding_bound)},
        {"cramer_quotient_rounding_bound", evaluate_cramer_quotient_bound},
    };
}

evaluation_table make_constant_evaluations()
{
    std::vector<std::pair<std::string, double>> const constants{
        {"double_epsilon", numeric::double_epsilon},
        {"unit_roundoff", numeric::unit_roundoff},
        {"square_root_of_two", numeric::square_root_of_two},
        {"smallest_normal_double", numeric::smallest_normal_double},
        {"largest_finite_double", numeric::largest_finite_double},
        {"positive_infinity", numeric::positive_infinity},
        {"cross_product_rounding_units", numeric::cross_product_rounding_units},
        {"determinant3_rounding_units", numeric::determinant3_rounding_units},
        {"arrival_moment_ulps", numeric::arrival_moment_ulps},
        {"flat_stretch_bar_floors", numeric::flat_stretch_bar_floors},
        {"unit_cross_product_rounding_bound", numeric::unit_cross_product_rounding_bound},
        {"offset_rate_forward_rounding_bound", numeric::offset_rate_forward_rounding_bound},
        {"default_perceptual_floor", numeric::default_perceptual_floor},
        {"held_simultaneity_window", numeric::held_simultaneity_window},
        {"arithmetic_same_point_box", numeric::arithmetic_same_point_box.value},
        {"point_on_ray_sine_bar", numeric::point_on_ray_sine_bar.value},
        {"zero_rate_sine_bar", numeric::zero_rate_sine_bar.value},
    };
    evaluation_table table;
    for (auto const& [name, value] : constants)
    {
        table.emplace("constants/" + name, [value](token_reader&) { return answer_result(value); });
    }
    return table;
}

answers evaluate_nearest_exponent(token_reader& inputs)
{
    return answers{std::to_string(numeric::nearest_exponent(read_number(inputs)))};
}

answers evaluate_power_of_two(token_reader& inputs)
{
    return answer_result(numeric::power_of_two(read_integer(inputs)));
}

answers evaluate_degenerate_area_bar(token_reader& inputs)
{
    auto const [floor, perimeter] = read_fixed<2>(inputs, read_number);
    return answer_result(numeric::compute_degenerate_area_bar(skeleton_solver::perceptual_floor_length{floor},
                                                              numeric::perimeter_length{perimeter}));
}

answers evaluate_min_weight_turn_sine(token_reader& inputs)
{
    auto const [floor, difference] = read_fixed<2>(inputs, read_number);
    return answer_result(numeric::compute_min_weight_turn_sine(skeleton_solver::perceptual_floor_length{floor},
                                                               numeric::weight_difference{difference}));
}

answers evaluate_basis_sum_bound(token_reader& inputs)
{
    auto const [first, second] = read_fixed<2>(inputs, read_number);
    return answer_result(
        numeric::compute_basis_sum_rounding_bound(numeric::edge_weight{first}, numeric::edge_weight{second}));
}

answers evaluate_weighted_rate_sum_bound(token_reader& inputs)
{
    auto const [first_term, second_term, first_weight, second_weight] = read_fixed<4>(inputs, read_number);
    return answer_result(numeric::compute_weighted_rate_sum_rounding_bound(
        numeric::weighted_rate_term{first_term}, numeric::weighted_rate_term{second_term},
        numeric::edge_weight{first_weight}, numeric::edge_weight{second_weight}));
}

answers evaluate_determinant3_triple_sum(token_reader& inputs)
{
    auto const read_row = [](token_reader& from) { return read_fixed<3>(from, read_number); };
    auto const [row0, row1, row2] = read_fixed<3>(inputs, read_row);
    return answer_result(numeric::compute_determinant3_triple_sum(row0, row1, row2));
}

answers evaluate_cramer_quotient_bound(token_reader& inputs)
{
    auto const [numerator, denominator, quotient, determinant] = read_fixed<4>(inputs, read_number);
    return answer_result(numeric::compute_cramer_quotient_rounding_bound(
        numeric::numerator_triple_sum{numerator}, numeric::denominator_triple_sum{denominator},
        numeric::cramer_quotient{quotient}, numeric::cramer_determinant{determinant}));
}
}
