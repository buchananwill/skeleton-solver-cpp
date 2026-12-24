#include "solve_stages_flat_ring_states.h"

#include "boundary.h"
#include "default_floor.h"
#include "exterior_graph.h"
#include "geometry_roles.h"
#include "graph_edits.h"
#include "hypotenuse.h"
#include "ring_components.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solver_state.h"
#include "tolerances.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::vector2;
using skeleton_solver::detail::layer_reading;
using skeleton_solver::detail::layer_time;
using skeleton_solver::detail::newborn_ids;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::solver_tolerances;
using skeleton_solver::detail::wall_basis;
using skeleton_solver::detail::wavefront_ring;

vector2 make_east()
{
    return point(1, 0);
}

vector2 make_west()
{
    return point(-1, 0);
}

vector2 make_north()
{
    return point(0, 1);
}

vector2 make_south()
{
    return point(0, -1);
}

flat_wall make_front_wall(vector2 through, wall_basis basis)
{
    double const size = skeleton_solver::detail::compute_hypotenuse_slow(basis.value.x, basis.value.y);
    vector2 const normal = point(basis.value.y / size, -basis.value.x / size);
    return flat_wall{.from = point(through.x - normal.x, through.y - normal.y), .basis = basis};
}

solver_tolerances make_flat_tolerances(perceptual_floor_length floor)
{
    return solver_tolerances{.floor = floor,
                             .lane = skeleton_solver::detail::compute_coaxiality_floor(floor),
                             .resolution = skeleton_solver::detail::compute_angular_resolution(floor)};
}

solver_state make_flat_state(std::vector<flat_wall> const& walls, solver_tolerances tolerances)
{
    std::vector<vector2> sources;
    std::ranges::transform(walls, std::back_inserter(sources), [](flat_wall const& wall) { return wall.from; });
    auto const count = static_cast<int>(walls.size());
    skeleton_solver::graph solved =
        skeleton_solver::detail::make_exterior_graph(skeleton_solver::detail::prepared_boundary{
            .normalisation = {},
            .loops = {{.start = skeleton_solver::exterior_id{0}, .count = count}},
            .loop_maps = {},
            .vertices = sources,
            .weights = std::vector<double>(walls.size(), 1.0),
            .diagnostics = {},
            .perceptual_floor = tolerances.floor});
    for (std::size_t index = 0; index < walls.size(); ++index)
    {
        vector2 const basis = walls[index].basis.value;
        double const size = skeleton_solver::detail::compute_hypotenuse_slow(basis.x, basis.y);
        solved.edges[index].basis = point(basis.x / size, basis.y / size);
    }
    return solver_state{.graph = std::move(solved),
                        .accepted = std::vector<bool>(walls.size(), false),
                        .wavefront = std::vector<skeleton_solver::detail::wavefront_links>(walls.size()),
                        .memo = {},
                        .tolerances = tolerances,
                        .step_members = {},
                        .diagnostics = {}};
}

edge_id add_flat_member(solver_state& state, node_id source, clockwise_parent_number clockwise,
                        widdershins_parent_number widdershins)
{
    return add_hand_bisector(
        state, hand_bisector{.source = source,
                             .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{clockwise.value}},
                             .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{widdershins.value}},
                             .basis = state.graph.edges[static_cast<std::size_t>(clockwise.value)].basis});
}

edge_id add_flat_member(solver_state& state, vector2 at, clockwise_parent_number clockwise,
                        widdershins_parent_number widdershins)
{
    node_id const source = expect_value(skeleton_solver::detail::find_or_add_node(state.graph, at));
    return add_flat_member(state, source, clockwise, widdershins);
}

wavefront_ring add_walk(solver_state& state, std::vector<walk_step> const& walk)
{
    wavefront_ring ring;
    clockwise_parent_number previous = walk.back().clockwise;
    for (walk_step const step : walk)
    {
        ring.value.push_back(
            add_flat_member(state, step.at, step.clockwise, widdershins_parent_number{previous.value}));
        previous = step.clockwise;
    }
    return ring;
}

layer_reading make_newborn_reading(double time, wavefront_ring const& newborn)
{
    return layer_reading{.time = layer_time{time}, .newborn = newborn_ids{newborn.value}};
}

flat_scene make_flat_scene(solver_state state, wavefront_ring const& ring, double time)
{
    return flat_scene{.state = std::move(state), .ring = ring, .at = make_newborn_reading(time, ring)};
}

std::vector<flat_wall> make_base_walls()
{
    return {
        make_front_wall(point(0, 2), wall_basis{make_east()}), make_front_wall(point(5, 2), wall_basis{make_east()}),
        make_front_wall(point(10, 2), wall_basis{make_west()}), make_front_wall(point(0, 7), wall_basis{make_east()}),
        make_front_wall(point(0, 7), wall_basis{make_west()})};
}

wavefront_ring add_base_members(solver_state& state, std::array<vector2, 3> positions)
{
    return add_walk(state, {{.at = positions[0], .clockwise = clockwise_parent_number{base_t1}},
                            {.at = positions[1], .clockwise = clockwise_parent_number{base_t2}},
                            {.at = positions[2], .clockwise = clockwise_parent_number{base_b}}});
}

flat_scene make_base_scene(std::array<vector2, 3> positions, double time, perceptual_floor_length floor)
{
    solver_state state = make_flat_state(make_base_walls(), make_flat_tolerances(floor));
    wavefront_ring const ring = add_base_members(state, positions);
    return make_flat_scene(std::move(state), ring, time);
}

flat_scene make_base_line()
{
    return make_base_scene({point(2, 2), point(5, 2), point(8, 2)}, 1, default_floor);
}

solver_state make_ridge_state(solver_tolerances tolerances)
{
    return make_flat_state({make_front_wall(point(0, 2), wall_basis{make_east()}),
                            make_front_wall(point(10, 2), wall_basis{make_west()}),
                            make_front_wall(point(0, 0), wall_basis{make_north()}),
                            make_front_wall(point(10, 0), wall_basis{make_south()})},
                           tolerances);
}

flat_scene make_ridge_scene()
{
    solver_state state = make_ridge_state(make_flat_tolerances(default_floor));
    vector2 const p = point(2, 2);
    vector2 const q = point(8, 2);
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{3}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}},
                                                 {.at = p, .clockwise = clockwise_parent_number{2}}});
    return make_flat_scene(std::move(state), ring, 1);
}

flat_scene make_one_node_scene()
{
    flat_scene scene = make_base_line();
    vector2 const at = point(3, 2);
    wavefront_ring const ring{
        {add_flat_member(scene.state, at, clockwise_parent_number{base_t1}, widdershins_parent_number{base_b}),
         add_flat_member(scene.state, at, clockwise_parent_number{base_b}, widdershins_parent_number{base_t2}),
         add_flat_member(scene.state, at, clockwise_parent_number{base_t2}, widdershins_parent_number{base_t1})}};
    return make_flat_scene(std::move(scene.state), ring, 1);
}
}
