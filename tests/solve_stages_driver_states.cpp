#include "solve_stages_driver_states.h"

#include "boundary.h"
#include "solve_stages_checks.h"
#include "solver_state.h"
#include "step_input.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <cstddef>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::exterior_id;
using skeleton_solver::loop;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;

prepared_boundary make_rectangle_boundary()
{
    return make_boundary({point(0, 0), point(0, 2), point(4, 2), point(4, 0)},
                         {loop{.start = exterior_id{0}, .count = 4}});
}

prepared_boundary make_triangle_boundary()
{
    return make_boundary({point(0, 0), point(0, 3), point(4, 0)}, {loop{.start = exterior_id{0}, .count = 3}});
}

std::vector<std::vector<int>> list_step_inputs(std::vector<step_input> const& inputs)
{
    return list_id_groups(inputs, [](step_input const& input) { return input.members; });
}

std::vector<int> list_accepted_walls(solver_state const& state)
{
    std::vector<int> walls;
    for (int wall = 0; wall < state.graph.num_exterior_nodes; ++wall)
    {
        if (state.accepted[static_cast<std::size_t>(wall)])
        {
            walls.push_back(wall);
        }
    }
    return walls;
}
}
