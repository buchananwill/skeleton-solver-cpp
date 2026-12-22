#include "pointer_reach.h"

#include "input_points.h"
#include "segment_foot.h"

#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/solve_input.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
bool has_chosen(nearest_pick const& best)
{
    return !std::holds_alternative<std::monostate>(best.chosen);
}

void offer_input_vertices(nearest_pick& best, solve_input const& input, canvas_view view, canvas_point pointer)
{
    for (input_point const& point : make_input_points(input, view))
    {
        if (point.at)
        {
            offer_element(best, point.vertex, get_squared_distance({*point.at, pointer}));
        }
    }
}
}
