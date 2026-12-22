#include "input_points.h"

#include "id_count.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/solve_input.h>
#include <vector>

namespace skeleton_solver_demo::detail
{
std::vector<input_point> make_input_points(solve_input const& input, canvas_view view)
{
    std::vector<input_point> points;
    for (int place = 0; place < get_id_count(input.loops.size()); ++place)
    {
        std::vector<skeleton_solver::vector2> const& vertices = input.loops[static_cast<std::size_t>(place)].vertices;
        for (int at = 0; at < get_id_count(vertices.size()); ++at)
        {
            points.push_back({.vertex = {.loop = skeleton_solver::loop_index{place},
                                         .vertex = skeleton_solver::input_vertex_index{at}},
                              .at = map_to_canvas(view, vertices[static_cast<std::size_t>(at)])});
        }
    }
    return points;
}
}
