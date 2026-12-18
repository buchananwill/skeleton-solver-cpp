#include "geometry_roles.h"
#include "loop_crossing.h"
#include "numeric_adapters.h"
#include "numeric_answers.h"
#include "numeric_evaluations.h"
#include "planar_geometry.h"
#include "segment.h"
#include "token_reader.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] evaluation_table make_ring_evaluations();
[[nodiscard]] evaluation_table make_segment_evaluations();
[[nodiscard]] answers evaluate_point_in_polygon(token_reader& inputs);
[[nodiscard]] answers evaluate_first_crossing(token_reader& inputs);
[[nodiscard]] answers evaluate_intersect_segments(token_reader& inputs);
[[nodiscard]] answers evaluate_distance_to_supporting_line(token_reader& inputs);
[[nodiscard]] answers evaluate_distance_to_segment(token_reader& inputs);
[[nodiscard]] answers evaluate_endpoint_touch(token_reader& inputs);
[[nodiscard]] answers answer_hit(std::optional<numeric::segment_intersection> hit);
[[nodiscard]] answers answer_crossing(std::optional<numeric::loop_crossing> crossing);

evaluation_table make_planar_evaluations()
{
    evaluation_table table = make_ring_evaluations();
    table.merge(make_segment_evaluations());
    return table;
}

evaluation_table make_ring_evaluations()
{
    return evaluation_table{
        {"signed_area", of_ring(numeric::compute_signed_area)},
        {"ring_perimeter", of_ring(numeric::compute_ring_perimeter)},
        {"is_clockwise", of_ring(numeric::is_clockwise)},
        {"is_point_in_polygon", evaluate_point_in_polygon},
        {"find_first_crossing", evaluate_first_crossing},
    };
}

evaluation_table make_segment_evaluations()
{
    return evaluation_table{
        {"intersect_segments", evaluate_intersect_segments},
        {"distance_to_supporting_line", evaluate_distance_to_supporting_line},
        {"distance_to_segment", evaluate_distance_to_segment},
        {"is_endpoint_touch", evaluate_endpoint_touch},
    };
}

answers evaluate_point_in_polygon(token_reader& inputs)
{
    skeleton_solver::vector2 const point = read_point(inputs);
    return answer_result(numeric::is_point_in_polygon(point, read_counted(inputs, read_point)));
}

answers evaluate_first_crossing(token_reader& inputs)
{
    std::vector<skeleton_solver::vector2> const ring = read_counted(inputs, read_point);
    skeleton_solver::perceptual_floor_length const floor{read_number(inputs)};
    return answer_crossing(numeric::find_first_crossing(ring, floor));
}

answers evaluate_intersect_segments(token_reader& inputs)
{
    numeric::segment const first = read_segment(inputs);
    numeric::segment const second = read_segment(inputs);
    return answer_hit(numeric::intersect_segments(first, second));
}

answers evaluate_distance_to_supporting_line(token_reader& inputs)
{
    skeleton_solver::vector2 const point = read_point(inputs);
    return answer_result(numeric::compute_distance_to_supporting_line(point, read_segment(inputs)));
}

answers evaluate_distance_to_segment(token_reader& inputs)
{
    skeleton_solver::vector2 const point = read_point(inputs);
    return answer_result(numeric::compute_distance_to_segment(point, read_segment(inputs)));
}

answers evaluate_endpoint_touch(token_reader& inputs)
{
    auto const [parameter, length, floor] = read_fixed<3>(inputs, read_number);
    return answer_result(numeric::is_endpoint_touch(parameter, numeric::segment_length{length},
                                                    skeleton_solver::perceptual_floor_length{floor}));
}

answers answer_hit(std::optional<numeric::segment_intersection> hit)
{
    if (!hit)
    {
        return answers{false};
    }
    return answers{true, hit->first.value, hit->second.value, hit->point.x, hit->point.y};
}

answers answer_crossing(std::optional<numeric::loop_crossing> crossing)
{
    if (!crossing)
    {
        return answers{false};
    }
    return answers{true, std::to_string(crossing->first.value), std::to_string(crossing->second.value)};
}
}
