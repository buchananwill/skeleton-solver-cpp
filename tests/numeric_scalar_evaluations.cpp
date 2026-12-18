#include "binary_exponent.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "number_semantics.h"
#include "numeric_evaluations.h"
#include "numeric_tokens.h"
#include "tolerance_constants.h"
#include "tolerances.h"

#include <skeleton_solver/floor_lengths.h>

#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
namespace numeric = skeleton_solver::detail;

[[nodiscard]] evaluation_table make_semantics_evaluations();
[[nodiscard]] evaluation_table make_tolerance_evaluations();
[[nodiscard]] evaluation_table make_bound_evaluations();
[[nodiscard]] evaluation_table make_constant_evaluations();
[[nodiscard]] skeleton_solver::perceptual_floor_length read_floor(token_reader& inputs);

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
        {"is_nan", [](token_reader& inputs) { return answer_flag(numeric::is_nan(read_number(inputs))); }},
        {"is_finite", [](token_reader& inputs) { return answer_flag(numeric::is_finite(read_number(inputs))); }},
        {"is_truthy", [](token_reader& inputs) { return answer_flag(numeric::is_truthy(read_number(inputs))); }},
        {"minimum",
         [](token_reader& inputs) {
             auto const [first, second] = read_numbers<2>(inputs);
             return answer_number(numeric::minimum(first, second));
         }},
        {"maximum",
         [](token_reader& inputs) {
             auto const [first, second] = read_numbers<2>(inputs);
             return answer_number(numeric::maximum(first, second));
         }},
        {"minimum_of", [](token_reader& inputs) { return answer_number(numeric::minimum_of(read_list(inputs))); }},
        {"maximum_of", [](token_reader& inputs) { return answer_number(numeric::maximum_of(read_list(inputs))); }},
        {"hypotenuse",
         [](token_reader& inputs) {
             auto const [first, second] = read_numbers<2>(inputs);
             return answer_number(numeric::hypotenuse(first, second));
         }},
        {"nearest_exponent",
         [](token_reader& inputs) { return answers{std::to_string(numeric::nearest_exponent(read_number(inputs)))}; }},
        {"power_of_two",
         [](token_reader& inputs) { return answer_number(numeric::power_of_two(read_integer(inputs))); }},
    };
}

evaluation_table make_tolerance_evaluations()
{
    return evaluation_table{
        {"angular_resolution",
         [](token_reader& inputs) { return answer_number(numeric::angular_resolution(read_floor(inputs)).value); }},
        {"coaxiality_floor",
         [](token_reader& inputs) { return answer_number(numeric::coaxiality_floor(read_floor(inputs)).value); }},
        {"simultaneity_window",
         [](token_reader& inputs) { return answer_number(numeric::simultaneity_window(read_floor(inputs)).value); }},
        {"degenerate_area_bar",
         [](token_reader& inputs) {
             auto const [floor, perimeter] = read_numbers<2>(inputs);
             return answer_number(numeric::degenerate_area_bar(skeleton_solver::perceptual_floor_length{floor},
                                                               numeric::perimeter_length{perimeter}));
         }},
        {"max_weight_ratio",
         [](token_reader& inputs) { return answer_number(numeric::max_weight_ratio(read_floor(inputs))); }},
        {"min_weight_turn_sine",
         [](token_reader& inputs) {
             auto const [floor, difference] = read_numbers<2>(inputs);
             return answer_number(numeric::min_weight_turn_sine(skeleton_solver::perceptual_floor_length{floor},
                                                                numeric::weight_difference{difference})
                                      .value);
         }},
    };
}

evaluation_table make_bound_evaluations()
{
    return evaluation_table{
        {"basis_sum_rounding_bound",
         [](token_reader& inputs) {
             auto const [first, second] = read_numbers<2>(inputs);
             return answer_number(
                 numeric::basis_sum_rounding_bound(numeric::edge_weight{first}, numeric::edge_weight{second}));
         }},
        {"weighted_rate_sum_rounding_bound",
         [](token_reader& inputs) {
             auto const [first_term, second_term, first_weight, second_weight] = read_numbers<4>(inputs);
             return answer_number(numeric::weighted_rate_sum_rounding_bound(
                 numeric::weighted_rate_term{first_term}, numeric::weighted_rate_term{second_term},
                 numeric::edge_weight{first_weight}, numeric::edge_weight{second_weight}));
         }},
        {"determinant3_triple_sum",
         [](token_reader& inputs) {
             numeric::matrix3_row const row0 = read_row(inputs);
             numeric::matrix3_row const row1 = read_row(inputs);
             numeric::matrix3_row const row2 = read_row(inputs);
             return answer_number(numeric::determinant3_triple_sum(row0, row1, row2));
         }},
        {"determinant3_rounding_bound",
         [](token_reader& inputs) { return answer_number(numeric::determinant3_rounding_bound(read_number(inputs))); }},
        {"cramer_quotient_rounding_bound",
         [](token_reader& inputs) {
             auto const [numerator, denominator, quotient, determinant] = read_numbers<4>(inputs);
             return answer_number(numeric::cramer_quotient_rounding_bound(
                 numeric::numerator_triple_sum{numerator}, numeric::denominator_triple_sum{denominator},
                 numeric::cramer_quotient{quotient}, numeric::cramer_determinant{determinant}));
         }},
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
        table.emplace("constants/" + name, [value](token_reader&) { return answer_number(value); });
    }
    return table;
}

skeleton_solver::perceptual_floor_length read_floor(token_reader& inputs)
{
    return skeleton_solver::perceptual_floor_length{read_number(inputs)};
}
}
