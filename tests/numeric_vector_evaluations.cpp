#include "geometry_roles.h"
#include "numeric_evaluations.h"
#include "numeric_tokens.h"
#include "ray.h"
#include "ray_intersection.h"
#include "segment.h"
#include "vector_math.h"

#include <skeleton_solver/vector2.h>

#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
namespace numeric = skeleton_solver::detail;

[[nodiscard]] evaluation_table make_arithmetic_evaluations();
[[nodiscard]] evaluation_table make_basis_evaluations();
[[nodiscard]] evaluation_table make_predicate_evaluations();
[[nodiscard]] evaluation_table make_ray_evaluations();
[[nodiscard]] std::string_view spell_kind(numeric::intersection_kind kind);

evaluation_table make_vector_evaluations()
{
    evaluation_table table = make_arithmetic_evaluations();
    table.merge(make_basis_evaluations());
    table.merge(make_predicate_evaluations());
    table.merge(make_ray_evaluations());
    return table;
}

evaluation_table make_arithmetic_evaluations()
{
    return evaluation_table{
        {"add",
         [](token_reader& inputs) {
             auto const [first, second] = read_points<2>(inputs);
             return answer_point(numeric::add(first, second));
         }},
        {"subtract",
         [](token_reader& inputs) {
             auto const [first, second] = read_points<2>(inputs);
             return answer_point(numeric::subtract(first, second));
         }},
        {"scale",
         [](token_reader& inputs) {
             skeleton_solver::vector2 const vector = read_point(inputs);
             return answer_point(numeric::scale(vector, numeric::scale_factor{read_number(inputs)}));
         }},
        {"negate", [](token_reader& inputs) { return answer_point(numeric::negate(read_point(inputs))); }},
        {"rotate_clockwise_90",
         [](token_reader& inputs) { return answer_point(numeric::rotate_clockwise_90(read_point(inputs))); }},
        {"rotate_widdershins_90",
         [](token_reader& inputs) { return answer_point(numeric::rotate_widdershins_90(read_point(inputs))); }},
        {"cross",
         [](token_reader& inputs) {
             auto const [first, second] = read_points<2>(inputs);
             return answer_number(numeric::cross(first, second));
         }},
        {"dot",
         [](token_reader& inputs) {
             auto const [first, second] = read_points<2>(inputs);
             return answer_number(numeric::dot(first, second));
         }},
        {"size_of_vector",
         [](token_reader& inputs) { return answer_number(numeric::size_of_vector(read_point(inputs))); }},
    };
}

evaluation_table make_basis_evaluations()
{
    return evaluation_table{
        {"normalise_vector",
         [](token_reader& inputs) {
             numeric::normalised_vector const result = numeric::normalise_vector(read_point(inputs));
             return answers{result.direction.x, result.direction.y, result.length.value};
         }},
        {"make_basis", [](token_reader& inputs) { return answer_point(numeric::make_basis(read_segment(inputs))); }},
        {"make_weighted_bisected_basis",
         [](token_reader& inputs) {
             auto const [clockwise, widdershins] = read_points<2>(inputs);
             auto const [clockwise_speed, widdershins_speed] = read_numbers<2>(inputs);
             return answer_point(numeric::make_weighted_bisected_basis(
                 numeric::clockwise_basis{clockwise}, numeric::widdershins_basis{widdershins},
                 numeric::clockwise_weight{clockwise_speed}, numeric::widdershins_weight{widdershins_speed}));
         }},
        {"position_along_ray",
         [](token_reader& inputs) {
             numeric::ray const along = read_ray(inputs);
             return answer_point(numeric::position_along_ray(along, numeric::ray_distance{read_number(inputs)}));
         }},
        {"project_to_perpendicular",
         [](token_reader& inputs) {
             auto const [clockwise, widdershins] = read_points<2>(inputs);
             return answer_number(numeric::project_to_perpendicular(numeric::clockwise_basis{clockwise},
                                                                    numeric::widdershins_basis{widdershins},
                                                                    numeric::vector_length{read_number(inputs)}));
         }},
        {"project_from_perpendicular",
         [](token_reader& inputs) {
             auto const [clockwise, widdershins] = read_points<2>(inputs);
             return answer_number(numeric::project_from_perpendicular(
                 numeric::clockwise_basis{clockwise}, numeric::widdershins_basis{widdershins},
                 numeric::perpendicular_distance{read_number(inputs)}));
         }},
    };
}

evaluation_table make_predicate_evaluations()
{
    return evaluation_table{
        {"are_same_point",
         [](token_reader& inputs) {
             auto const [first, second] = read_points<2>(inputs);
             numeric::same_point_box const box{read_number(inputs)};
             return answer_flag(numeric::are_same_point(first, second, box));
         }},
        {"is_sine_below",
         [](token_reader& inputs) {
             auto const [first, second] = read_points<2>(inputs);
             numeric::sine_bar const bar{read_number(inputs)};
             return answer_flag(numeric::is_sine_below(first, second, bar));
         }},
        {"are_directions_same",
         [](token_reader& inputs) {
             auto const [first, second] = read_points<2>(inputs);
             numeric::sine_bar const bar{read_number(inputs)};
             return answer_flag(numeric::are_directions_same(first, second, bar));
         }},
        {"is_offset_rate_zero",
         [](token_reader& inputs) { return answer_flag(numeric::is_offset_rate_zero(read_number(inputs))); }},
    };
}

evaluation_table make_ray_evaluations()
{
    return evaluation_table{
        {"lateral_offset",
         [](token_reader& inputs) {
             auto const [separation, basis] = read_points<2>(inputs);
             return answer_number(
                 numeric::lateral_offset(numeric::separation_vector{separation}, numeric::ray_basis{basis}));
         }},
        {"symmetric_lateral_offset",
         [](token_reader& inputs) {
             auto const [separation, first, second] = read_points<3>(inputs);
             return answer_number(numeric::symmetric_lateral_offset(
                 numeric::separation_vector{separation}, numeric::ray_basis{first}, numeric::ray_basis{second}));
         }},
        {"intersect_rays",
         [](token_reader& inputs) {
             numeric::ray const first = read_ray(inputs);
             numeric::ray const second = read_ray(inputs);
             auto const [lane, resolution] = read_numbers<2>(inputs);
             numeric::ray_intersection const met = numeric::intersect_rays(
                 first, second, numeric::coaxiality_floor_length{lane}, numeric::sine_bar{resolution});
             return answers{met.first.value, met.second.value, std::string{spell_kind(met.kind)}};
         }},
    };
}

std::string_view spell_kind(numeric::intersection_kind kind)
{
    switch (kind)
    {
    case numeric::intersection_kind::converging:
        return "converging";
    case numeric::intersection_kind::head_on:
        return "head_on";
    case numeric::intersection_kind::parallel:
        return "parallel";
    case numeric::intersection_kind::diverging:
        return "diverging";
    case numeric::intersection_kind::identical_source:
        return "identical_source";
    case numeric::intersection_kind::co_linear_from_1:
        return "co_linear_from_1";
    case numeric::intersection_kind::co_linear_from_2:
        return "co_linear_from_2";
    }
    return "unknown";
}
}
