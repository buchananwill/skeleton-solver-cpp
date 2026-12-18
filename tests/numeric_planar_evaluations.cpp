#include "geometry_roles.h"
#include "loop_crossing.h"
#include "numeric_evaluations.h"
#include "numeric_tokens.h"
#include "planar_geometry.h"
#include "segment.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
namespace numeric = skeleton_solver::detail;

[[nodiscard]] evaluation_table make_ring_evaluations();
[[nodiscard]] evaluation_table make_segment_evaluations();
[[nodiscard]] answers answer_hit(std::optional<numeric::segment_intersection> const& hit);
[[nodiscard]] answers answer_crossing(std::optional<numeric::loop_crossing> const& crossing);

evaluation_table make_planar_evaluations()
{
    evaluation_table table = make_ring_evaluations();
    table.merge(make_segment_evaluations());
    return table;
}

evaluation_table make_ring_evaluations()
{
    return evaluation_table{
        {"signed_area", [](token_reader& inputs) { return answer_number(numeric::signed_area(read_ring(inputs))); }},
        {"ring_perimeter",
         [](token_reader& inputs) { return answer_number(numeric::ring_perimeter(read_ring(inputs)).value); }},
        {"is_clockwise", [](token_reader& inputs) { return answer_flag(numeric::is_clockwise(read_ring(inputs))); }},
        {"is_point_in_polygon",
         [](token_reader& inputs) {
             skeleton_solver::vector2 const point = read_point(inputs);
             return answer_flag(numeric::is_point_in_polygon(point, read_ring(inputs)));
         }},
        {"find_first_crossing",
         [](token_reader& inputs) {
             std::vector<skeleton_solver::vector2> const ring = read_ring(inputs);
             skeleton_solver::perceptual_floor_length const floor{read_number(inputs)};
             return answer_crossing(numeric::find_first_crossing(ring, floor));
         }},
    };
}

evaluation_table make_segment_evaluations()
{
    return evaluation_table{
        {"intersect_segments",
         [](token_reader& inputs) {
             numeric::segment const first = read_segment(inputs);
             numeric::segment const second = read_segment(inputs);
             return answer_hit(numeric::intersect_segments(first, second));
         }},
        {"distance_to_supporting_line",
         [](token_reader& inputs) {
             skeleton_solver::vector2 const point = read_point(inputs);
             return answer_number(numeric::distance_to_supporting_line(point, read_segment(inputs)));
         }},
        {"distance_to_segment",
         [](token_reader& inputs) {
             skeleton_solver::vector2 const point = read_point(inputs);
             return answer_number(numeric::distance_to_segment(point, read_segment(inputs)));
         }},
        {"is_endpoint_touch",
         [](token_reader& inputs) {
             auto const [parameter, length, floor] = read_numbers<3>(inputs);
             return answer_flag(numeric::is_endpoint_touch(parameter, numeric::segment_length{length},
                                                           skeleton_solver::perceptual_floor_length{floor}));
         }},
    };
}

answers answer_hit(std::optional<numeric::segment_intersection> const& hit)
{
    if (!hit)
    {
        return answer_flag(false);
    }
    return answers{std::string{"1"}, hit->first.value, hit->second.value, hit->point.x, hit->point.y};
}

answers answer_crossing(std::optional<numeric::loop_crossing> const& crossing)
{
    if (!crossing)
    {
        return answer_flag(false);
    }
    return answers{std::string{"1"}, std::to_string(crossing->first.value), std::to_string(crossing->second.value)};
}
}
