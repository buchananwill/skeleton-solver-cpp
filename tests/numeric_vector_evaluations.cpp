#include "direction_angle.h"
#include "geometry_roles.h"
#include "numeric_adapters.h"
#include "numeric_answers.h"
#include "numeric_evaluations.h"
#include "ray.h"
#include "ray_intersection.h"
#include "segment.h"
#include "token_reader.h"
#include "vector_math.h"

#include <skeleton_solver/vector2.h>

#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] evaluation_table make_arithmetic_evaluations();
[[nodiscard]] evaluation_table make_basis_evaluations();
[[nodiscard]] evaluation_table make_predicate_evaluations();
[[nodiscard]] evaluation_table make_ray_evaluations();
[[nodiscard]] answers evaluate_scale(token_reader& inputs);
[[nodiscard]] answers evaluate_direction_angle(token_reader& inputs);
[[nodiscard]] answers evaluate_normalise_vector(token_reader& inputs);
[[nodiscard]] answers evaluate_make_basis(token_reader& inputs);
[[nodiscard]] answers evaluate_weighted_bisected_basis(token_reader& inputs);
[[nodiscard]] answers evaluate_position_along_ray(token_reader& inputs);
[[nodiscard]] answers evaluate_project_to_perpendicular(token_reader& inputs);
[[nodiscard]] answers evaluate_project_from_perpendicular(token_reader& inputs);
[[nodiscard]] answers evaluate_lateral_offset(token_reader& inputs);
[[nodiscard]] answers evaluate_symmetric_lateral_offset(token_reader& inputs);
[[nodiscard]] answers evaluate_intersect_rays(token_reader& inputs);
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
        {"add", of_two_points(numeric::add)},
        {"subtract", of_two_points(numeric::subtract)},
        {"scale", evaluate_scale},
        {"negate", of_point(numeric::negate)},
        {"rotate_clockwise_90", of_point(numeric::rotate_clockwise_90)},
        {"rotate_widdershins_90", of_point(numeric::rotate_widdershins_90)},
        {"cross", of_two_points(numeric::cross)},
        {"dot", of_two_points(numeric::dot)},
        {"size_of_vector", of_point(numeric::size_of_vector)},
        {"direction_angle", evaluate_direction_angle},
    };
}

evaluation_table make_basis_evaluations()
{
    return evaluation_table{
        {"normalise_vector", evaluate_normalise_vector},
        {"make_basis", evaluate_make_basis},
        {"make_weighted_bisected_basis", evaluate_weighted_bisected_basis},
        {"position_along_ray", evaluate_position_along_ray},
        {"project_to_perpendicular", evaluate_project_to_perpendicular},
        {"project_from_perpendicular", evaluate_project_from_perpendicular},
    };
}

evaluation_table make_predicate_evaluations()
{
    return evaluation_table{
        {"are_same_point", of_two_points_and_bar<numeric::same_point_box>(numeric::are_same_point)},
        {"is_sine_below", of_two_points_and_bar<numeric::sine_bar>(numeric::is_sine_below)},
        {"are_directions_same", of_two_points_and_bar<numeric::sine_bar>(numeric::are_directions_same)},
        {"is_offset_rate_zero", of_number(numeric::is_offset_rate_zero)},
    };
}

evaluation_table make_ray_evaluations()
{
    return evaluation_table{
        {"lateral_offset", evaluate_lateral_offset},
        {"symmetric_lateral_offset", evaluate_symmetric_lateral_offset},
        {"intersect_rays", evaluate_intersect_rays},
    };
}

answers evaluate_scale(token_reader& inputs)
{
    skeleton_solver::vector2 const vector = read_point(inputs);
    return answer_result(numeric::scale(vector, numeric::scale_factor{read_number(inputs)}));
}

answers evaluate_direction_angle(token_reader& inputs)
{
    auto const [y, x] = read_fixed<2>(inputs, read_number);
    return answer_result(numeric::compute_direction_angle(skeleton_solver::vector2{.x = x, .y = y}));
}

answers evaluate_normalise_vector(token_reader& inputs)
{
    numeric::normalised_vector const result = numeric::normalise_vector(read_point(inputs));
    return answers{result.direction.x, result.direction.y, result.length.value};
}

answers evaluate_make_basis(token_reader& inputs)
{
    numeric::segment const between = read_segment(inputs);
    return answer_result(numeric::make_basis(between));
}

answers evaluate_weighted_bisected_basis(token_reader& inputs)
{
    auto const [clockwise, widdershins] = read_fixed<2>(inputs, read_point);
    auto const [clockwise_speed, widdershins_speed] = read_fixed<2>(inputs, read_number);
    return answer_result(numeric::make_weighted_bisected_basis(
        numeric::clockwise_basis{clockwise}, numeric::widdershins_basis{widdershins},
        numeric::clockwise_weight{clockwise_speed}, numeric::widdershins_weight{widdershins_speed}));
}

answers evaluate_position_along_ray(token_reader& inputs)
{
    numeric::ray const along = read_ray(inputs);
    return answer_result(numeric::position_along_ray(along, numeric::ray_distance{read_number(inputs)}));
}

answers evaluate_project_to_perpendicular(token_reader& inputs)
{
    auto const [separation, wall] = read_fixed<2>(inputs, read_point);
    return answer_result(numeric::project_to_perpendicular(
        numeric::separation_basis{separation}, numeric::wall_basis{wall}, numeric::vector_length{read_number(inputs)}));
}

answers evaluate_project_from_perpendicular(token_reader& inputs)
{
    auto const [bisector, wall] = read_fixed<2>(inputs, read_point);
    return answer_result(numeric::project_from_perpendicular(numeric::bisector_basis{bisector},
                                                             numeric::wall_basis{wall},
                                                             numeric::perpendicular_distance{read_number(inputs)}));
}

answers evaluate_lateral_offset(token_reader& inputs)
{
    auto const [separation, basis] = read_fixed<2>(inputs, read_point);
    return answer_result(
        numeric::compute_lateral_offset(numeric::separation_vector{separation}, numeric::ray_basis{basis}));
}

answers evaluate_symmetric_lateral_offset(token_reader& inputs)
{
    auto const [separation, first, second] = read_fixed<3>(inputs, read_point);
    return answer_result(numeric::compute_symmetric_lateral_offset(
        numeric::separation_vector{separation}, numeric::ray_basis{first}, numeric::ray_basis{second}));
}

answers evaluate_intersect_rays(token_reader& inputs)
{
    numeric::ray const first = read_ray(inputs);
    numeric::ray const second = read_ray(inputs);
    auto const [lane, resolution] = read_fixed<2>(inputs, read_number);
    numeric::ray_intersection const met =
        numeric::intersect_rays(first, second, numeric::coaxiality_floor_length{lane}, numeric::sine_bar{resolution});
    return answers{met.first.value, met.second.value, std::string{spell_kind(met.kind)}};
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
