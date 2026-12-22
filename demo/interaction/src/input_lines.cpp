#include "input_lines.h"

#include "canvas_lines.h"
#include "id_count.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/loop_class.h>
#include <skeleton_solver_demo/solve_input.h>
#include <vector>

namespace skeleton_solver_demo::detail
{
std::vector<input_line> make_input_lines(solve_input const& input, canvas_view view)
{
    std::vector<input_line> lines;
    for (int place = 0; place < get_id_count(input.loops.size()); ++place)
    {
        std::vector<skeleton_solver::vector2> const& vertices = input.loops[static_cast<std::size_t>(place)].vertices;
        element_class const drawn_as = get_loop_class(static_cast<std::size_t>(place));
        for (int at = 0; at < get_id_count(vertices.size()); ++at)
        {
            auto const from = static_cast<std::size_t>(at);
            lines.push_back(
                {.edge = {.loop = skeleton_solver::loop_index{place}, .edge = skeleton_solver::input_edge_index{at}},
                 .drawn_as = drawn_as,
                 .ends = map_ends(view, {vertices[from], vertices[(from + 1) % vertices.size()]})});
        }
    }
    return lines;
}
}
