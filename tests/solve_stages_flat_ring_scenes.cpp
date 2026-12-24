#include "solve_stages_flat_ring_scenes.h"

#include "default_floor.h"
#include "flat_rings.h"
#include "geometry_roles.h"
#include "ring_components.h"
#include "solve_stages_checks.h"
#include "solve_stages_flat_ring_states.h"
#include "solve_stages_layer_link_states.h"
#include "solver_state.h"
#include "step_failure.h"
#include "tolerances.h"
#include "vector_math.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <cstddef>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::vector2;
using skeleton_solver::detail::find_flat_ring_plan;
using skeleton_solver::detail::flat_ring_plan;
using skeleton_solver::detail::layer_reading;
using skeleton_solver::detail::layer_time;
using skeleton_solver::detail::negate;
using skeleton_solver::detail::newborn_ids;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::solver_tolerances;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::subtract;
using skeleton_solver::detail::wall_basis;
using skeleton_solver::detail::wavefront_ring;

[[nodiscard]] std::vector<flat_wall> make_tilted_walls();
[[nodiscard]] flat_scene make_walk_scene(std::vector<vector2> const& walk);
[[nodiscard]] flat_scene make_first_member_old(flat_scene scene);
[[nodiscard]] vector2 get_middle(vector2 first, vector2 second);

flat_scene make_rotated_base_line()
{
    flat_scene scene = make_base_line();
    return flat_scene{.state = std::move(scene.state),
                      .ring = wavefront_ring{{scene.ring.value[1], scene.ring.value[2], scene.ring.value[0]}},
                      .at = std::move(scene.at)};
}

// a at P (2, 2), m1 at M (4, 2), m2 at N (6, 2) and b at Q (8, 2): the top walls run P–M, M–N and N–Q, and one bottom
// wall runs Q–P.
flat_scene make_two_cuts_scene()
{
    solver_state state = make_flat_state(
        {make_front_wall(point(0, 2), wall_basis{make_east()}), make_front_wall(point(5, 2), wall_basis{make_east()}),
         make_front_wall(point(7, 2), wall_basis{make_east()}), make_front_wall(point(10, 2), wall_basis{make_west()})},
        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_numbered_walk(state, {point(2, 2), point(4, 2), point(6, 2), point(8, 2)});
    return make_flat_scene(std::move(state), ring, 1);
}

// P (0, 0) to Q (1, 0.0125) at the tilted floor: the first wall runs east through `front_through`, along the segment at
// the resolution and off one of its ends by 0.0125, and the second back along it.
flat_scene make_tilted_segment_scene(vector2 front_through)
{
    vector2 const p = point(0, 0);
    solver_state state = make_flat_state(
        {make_front_wall(front_through, wall_basis{make_east()}), make_front_wall(p, wall_basis{point(-1, -0.0125)})},
        make_flat_tolerances(tilted_floor));
    wavefront_ring const ring = add_numbered_walk(state, {p, point(1, 0.0125)});
    return make_flat_scene(std::move(state), ring, 1);
}

// P to Q and back twice, on four walls.
flat_scene make_cover_count_scene()
{
    solver_state state = make_flat_state(
        {make_front_wall(point(0, 2), wall_basis{make_east()}), make_front_wall(point(5, 2), wall_basis{make_east()}),
         make_front_wall(point(10, 2), wall_basis{make_west()}), make_front_wall(point(5, 2), wall_basis{make_west()})},
        make_flat_tolerances(default_floor));
    vector2 const p = point(2, 2);
    vector2 const q = point(8, 2);
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{2}},
                                                 {.at = p, .clockwise = clockwise_parent_number{1}},
                                                 {.at = q, .clockwise = clockwise_parent_number{3}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// A triangle P (0, 0), Q (0, 4), R (4, 0) traced twice the same way, on two walls a side.
flat_scene make_same_way_scene()
{
    vector2 const p = point(0, 0);
    vector2 const q = point(0, 4);
    vector2 const r = point(4, 0);
    vector2 const down = point(1, -1);
    solver_state state =
        make_flat_state({make_front_wall(p, wall_basis{make_north()}), make_front_wall(q, wall_basis{down}),
                         make_front_wall(r, wall_basis{make_west()}), make_front_wall(p, wall_basis{make_north()}),
                         make_front_wall(q, wall_basis{down}), make_front_wall(r, wall_basis{make_west()})},
                        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_numbered_walk(state, {p, q, r, p, q, r});
    return make_flat_scene(std::move(state), ring, 1);
}

// Two walls tilted 0.01 either way of the line from P (0, 0) to Q (1, 0), 0.02 from antiparallel, at the tilted floor:
// the two components are the cosine and sine of 0.01. A third wall, north, is the clockwise parent of a member at Q
// that begins no segment.
std::vector<flat_wall> make_tilted_walls()
{
    double const cosine = 0.9999500004166653;
    double const sine = 0.009999833334166664;
    vector2 const middle = point(0.5, 0);
    return {make_front_wall(middle, wall_basis{point(cosine, sine)}),
            make_front_wall(middle, wall_basis{point(-cosine, sine)}),
            make_front_wall(point(1, 5), wall_basis{make_north()})};
}

flat_scene make_not_antiparallel_scene()
{
    solver_state state = make_flat_state(make_tilted_walls(), make_flat_tolerances(tilted_floor));
    vector2 const p = point(0, 0);
    vector2 const q = point(1, 0);
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{2}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// The tilted pair's P–Q, its first pair, then the triangle P, D (0, -1), E (-1, 0) traced twice the same way, on walls
// 3 south, 4 along D–E and 5 east: P–Q's walls are not antiparallel, and P–D, seen later, is covered twice one way.
flat_scene make_not_antiparallel_then_same_way_scene()
{
    vector2 const p = point(0, 0);
    vector2 const q = point(1, 0);
    vector2 const d = point(0, -1);
    vector2 const e = point(-1, 0);
    std::vector<flat_wall> walls = make_tilted_walls();
    walls.push_back(make_front_wall(p, wall_basis{make_south()}));
    walls.push_back(make_front_wall(d, wall_basis{point(-1, 1)}));
    walls.push_back(make_front_wall(e, wall_basis{make_east()}));
    solver_state state = make_flat_state(walls, make_flat_tolerances(tilted_floor));
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{2}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}},
                                                 {.at = p, .clockwise = clockwise_parent_number{3}},
                                                 {.at = d, .clockwise = clockwise_parent_number{4}},
                                                 {.at = e, .clockwise = clockwise_parent_number{5}},
                                                 {.at = p, .clockwise = clockwise_parent_number{3}},
                                                 {.at = d, .clockwise = clockwise_parent_number{4}},
                                                 {.at = e, .clockwise = clockwise_parent_number{5}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// A ring at the default floor whose every step runs on its own wall, through the step's start and along the step.
flat_scene make_walk_scene(std::vector<vector2> const& walk)
{
    std::vector<flat_wall> walls;
    for (std::size_t index = 0; index < walk.size(); ++index)
    {
        vector2 const next = walk[(index + 1) % walk.size()];
        walls.push_back(make_front_wall(walk[index], wall_basis{subtract(next, walk[index])}));
    }
    solver_state state = make_flat_state(walls, make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_numbered_walk(state, walk);
    return make_flat_scene(std::move(state), ring, 1);
}

// Stretches A–B and C–D, which A–C joins into one tour.
flat_scene make_tour_scene(std::array<vector2, 4> nodes)
{
    auto const [a, b, c, d] = nodes;
    return make_walk_scene({a, b, a, c, d, c});
}

// Stretches A–B, B–C and C–D, walked out to D and back.
flat_scene make_chain_scene(std::array<vector2, 4> nodes)
{
    auto const [a, b, c, d] = nodes;
    return make_walk_scene({a, b, c, d, c, b});
}

// The triangle P, Q, R traced round and back: three stretches on three nodes, a cycle.
flat_scene make_cycle_scene()
{
    vector2 const p = point(0, 0);
    vector2 const q = point(0, 4);
    vector2 const r = point(4, 0);
    solver_state state =
        make_flat_state({make_front_wall(p, wall_basis{make_north()}), make_front_wall(q, wall_basis{point(1, -1)}),
                         make_front_wall(r, wall_basis{make_west()}), make_front_wall(p, wall_basis{make_east()}),
                         make_front_wall(r, wall_basis{point(-1, 1)}), make_front_wall(q, wall_basis{make_south()})},
                        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_numbered_walk(state, {p, q, r, p, r, q});
    return make_flat_scene(std::move(state), ring, 1);
}

// An L of two stretches, P (0, 0)–Q on the x axis, first, and P–R on the y axis: a tree, not on one line.
flat_scene make_l_scene(vector2 q, vector2 r)
{
    vector2 const p = point(0, 0);
    solver_state state =
        make_flat_state({make_front_wall(p, wall_basis{make_east()}), make_front_wall(p, wall_basis{make_west()}),
                         make_front_wall(p, wall_basis{make_north()}), make_front_wall(p, wall_basis{make_south()})},
                        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_numbered_walk(state, {p, q, p, r});
    return make_flat_scene(std::move(state), ring, 1);
}

vector2 get_middle(vector2 first, vector2 second)
{
    return point((first.x + second.x) / 2, (first.y + second.y) / 2);
}

// Two stretches end to end at the tilted floor, each on a pair of walls through its middle: the walk P, M, Q, M on the
// first basis, the second, the second reversed and the first reversed.
flat_scene make_bent_line_scene(std::array<vector2, 3> nodes, wall_basis first_basis, wall_basis second_basis)
{
    vector2 const first_middle = get_middle(nodes[0], nodes[1]);
    vector2 const second_middle = get_middle(nodes[1], nodes[2]);
    solver_state state =
        make_flat_state({make_front_wall(first_middle, first_basis), make_front_wall(second_middle, second_basis),
                         make_front_wall(second_middle, wall_basis{negate(second_basis.value)}),
                         make_front_wall(first_middle, wall_basis{negate(first_basis.value)})},
                        make_flat_tolerances(tilted_floor));
    wavefront_ring const ring = add_numbered_walk(state, {nodes[0], nodes[1], nodes[2], nodes[1]});
    return make_flat_scene(std::move(state), ring, 1);
}

// The base ring with a level member at `at` for each pair of walls, after b, all newborn.
flat_scene
make_level_scene(vector2 at,
                 std::vector<std::pair<clockwise_parent_number, widdershins_parent_number>> const& extra_walls)
{
    flat_scene scene = make_base_line();
    wavefront_ring ring = scene.ring;
    for (auto const& [clockwise, widdershins] : extra_walls)
    {
        ring.value.push_back(add_flat_member(scene.state, at, clockwise, widdershins));
    }
    return make_flat_scene(std::move(scene.state), ring, 1);
}

// A scene of three members, reread with the first, a level member, older than the layer.
flat_scene make_first_member_old(flat_scene scene)
{
    newborn_ids newborn{{scene.ring.value[1], scene.ring.value[2]}};
    return reread_scene(std::move(scene), std::move(newborn));
}

flat_scene make_old_level_scene()
{
    return make_first_member_old(make_base_line());
}

flat_scene make_old_level_on_one_node_scene()
{
    return make_first_member_old(make_one_node_scene());
}

// The walk P, Q, R, P, Q, S, Q, S, Q, R with S (0, 6): P–Q is covered twice the same way, and Q–S, seen later, four
// times.
flat_scene make_doubled_pair_count_scene()
{
    vector2 const p = point(0, 0);
    vector2 const q = point(0, 4);
    vector2 const r = point(4, 0);
    vector2 const s = point(0, 6);
    solver_state state =
        make_flat_state({make_front_wall(p, wall_basis{make_north()}), make_front_wall(q, wall_basis{point(1, -1)}),
                         make_front_wall(r, wall_basis{make_west()}), make_front_wall(s, wall_basis{make_south()})},
                        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}},
                                                 {.at = r, .clockwise = clockwise_parent_number{2}},
                                                 {.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{0}},
                                                 {.at = s, .clockwise = clockwise_parent_number{3}},
                                                 {.at = q, .clockwise = clockwise_parent_number{0}},
                                                 {.at = s, .clockwise = clockwise_parent_number{3}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}},
                                                 {.at = r, .clockwise = clockwise_parent_number{2}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// x, a level member at P off every stretch, comes first, and the old b last.
flat_scene make_off_stretch_before_old_scene()
{
    flat_scene scene = make_base_line();
    edge_id const x =
        add_flat_member(scene.state, point(2, 2), clockwise_parent_number{base_t3}, widdershins_parent_number{base_b2});
    std::vector<edge_id> const& base = scene.ring.value;
    return flat_scene{.state = std::move(scene.state),
                      .ring = wavefront_ring{{x, base[0], base[1], base[2]}},
                      .at = layer_reading{.time = layer_time{1}, .newborn = newborn_ids{{x, base[0], base[1]}}}};
}

// x1 runs a's way along P–M, doubling it, and x2, after it, runs along no stretch.
flat_scene make_doubled_after_off_stretch_scene()
{
    return make_level_scene(point(2, 2), {{clockwise_parent_number{base_t1}, widdershins_parent_number{base_b}},
                                          {clockwise_parent_number{base_t3}, widdershins_parent_number{base_b2}}});
}

// The base ring with stretches of `length`.
flat_scene make_bar_scene(double length, perceptual_floor_length floor)
{
    return make_base_scene({point(2, 2), point(2 + length, 2), point(2 + 2 * length, 2)}, 1, floor);
}

// p {T | B} at P (2, 2) and q {B | T} at Q (8, 2), of ids 4 and 5: two nodes and one stretch.
flat_scene make_pair_scene(solver_tolerances tolerances)
{
    solver_state state = make_ridge_state(tolerances);
    wavefront_ring const ring = add_numbered_walk(state, {point(2, 2), point(8, 2)});
    return make_flat_scene(std::move(state), ring, 1);
}

// The pair at a NaN floor, which every earlier clause passes.
flat_scene make_pair_at_nan_floor_scene()
{
    return make_pair_scene(
        solver_tolerances{.floor = perceptual_floor_length{not_a_number},
                          .lane = skeleton_solver::detail::coaxiality_floor_length{not_a_number},
                          .resolution = skeleton_solver::detail::compute_angular_resolution(default_floor)});
}

step_result<flat_ring_plan> read_verdict(flat_scene const& scene)
{
    std::vector<vector2> const polygon = skeleton_solver::detail::find_ring_polygon(scene.state, scene.ring, scene.at);
    return find_flat_ring_plan(scene.state, scene.ring, scene.at, polygon);
}
}
