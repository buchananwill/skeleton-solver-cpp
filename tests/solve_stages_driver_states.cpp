#include "solve_stages_driver_states.h"

#include "boundary.h"
#include "collision_event.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_input.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <cstddef>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::exterior_id;
using skeleton_solver::loop;
using skeleton_solver::detail::failure_source;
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

prepared_boundary make_notched_boundary()
{
    return make_boundary({point(0, 0), point(0, 4), point(3, 4), point(4, 1), point(5, 4), point(8, 4), point(8, 0)},
                         {loop{.start = exterior_id{0}, .count = 7}});
}

prepared_boundary make_diamond_hole_boundary()
{
    return make_holed_quad_boundary(
        {point(0, 0), point(0, 10), point(10, 10), point(10, 0), point(3, 4), point(4, 5), point(3, 6), point(2, 5)});
}

std::vector<ring_numbers> make_hole_of_two_rings()
{
    return {ring_numbers{{12, 13}}, ring_numbers{{14, 15}}};
}

void link_rings(solver_state& state, std::vector<ring_numbers> const& rings)
{
    for (ring_numbers const& ring : rings)
    {
        link_ring(state, ring.value);
    }
}

solver_state make_lone_child_state()
{
    solver_state state = make_initialised_state(make_square_boundary());
    accept_hand_edge(state, skeleton_solver::edge_id{7});
    plant_split(state, {.event = {.distance{0.5},
                                  .position = point(0.5, 0.5),
                                  .instigator{4},
                                  .target{2},
                                  .type = skeleton_solver::detail::collision_type::interior_against_exterior},
                        .segment = make_square_segment(
                            exterior_id{2}, skeleton_solver::detail::segment_from_id{skeleton_solver::edge_id{6}},
                            skeleton_solver::detail::segment_to_id{skeleton_solver::edge_id{7}})});
    return state;
}

std::vector<std::vector<int>> list_step_inputs(std::vector<step_input> const& inputs)
{
    return list_id_groups(inputs, [](step_input const& input) { return input.members; });
}

std::vector<std::vector<int>> list_failure_sources(std::vector<failure_source> const& sources)
{
    return list_id_groups(sources, [](failure_source const& source) { return source.members; });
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
