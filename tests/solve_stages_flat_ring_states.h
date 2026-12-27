#pragma once

#include "geometry_roles.h"
#include "ring_components.h"
#include "solve_stages_layer_link_states.h"
#include "solver_state.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <vector>

// flat-rings.ts's hand-built rings (holed-flat-and-third-front.test.ts), for the flat ring rows of
// skeleton.solve_stages: walls whose fronts stand at time 1 where the rows say, and members sourced where they stand.
namespace skeleton_solver_tests::detail
{
// A wall of a hand-built state: its source and its basis, normalised when the state is made; every weight is 1.
struct flat_wall
{
    skeleton_solver::vector2 from;
    skeleton_solver::detail::wall_basis basis;
};

// A state, the ring under test and the layer it is read at.
struct flat_scene
{
    skeleton_solver::detail::solver_state state;
    skeleton_solver::detail::wavefront_ring ring;
    skeleton_solver::detail::layer_reading at;
};

// A member of a walk round a ring: where it stands and its clockwise parent.
struct walk_step
{
    skeleton_solver::vector2 at;
    clockwise_parent_number clockwise;
};

// The base line ring's walls: T1 and T2 run east with fronts on y = 2, B runs west with its front there too, and T3
// and B2 are a second antiparallel pair, on y = 7, that no stretch runs on.
inline constexpr int base_t1 = 0;
inline constexpr int base_t2 = 1;
inline constexpr int base_b = 2;
inline constexpr int base_t3 = 3;
inline constexpr int base_b2 = 4;

[[nodiscard]] skeleton_solver::vector2 make_east();
[[nodiscard]] skeleton_solver::vector2 make_west();
[[nodiscard]] skeleton_solver::vector2 make_north();
[[nodiscard]] skeleton_solver::vector2 make_south();
// wallWithFrontThrough: a wall whose front at time 1 runs through `through`, its source one weight behind.
[[nodiscard]] flat_wall make_front_wall(skeleton_solver::vector2 through, skeleton_solver::detail::wall_basis basis);
[[nodiscard]] skeleton_solver::detail::solver_tolerances
make_flat_tolerances(skeleton_solver::perceptual_floor_length floor);
// One loop of one exterior edge for each wall, its source at the wall's and its basis the wall's, normalised.
[[nodiscard]] skeleton_solver::detail::solver_state
make_flat_state(std::vector<flat_wall> const& walls, skeleton_solver::detail::solver_tolerances tolerances);
// member: a bisector between two walls, sourced at `source`, along its clockwise wall.
skeleton_solver::edge_id add_flat_member(skeleton_solver::detail::solver_state& state, skeleton_solver::node_id source,
                                         clockwise_parent_number clockwise, widdershins_parent_number widdershins);
// The same, sourced at a node found or added where it stands.
skeleton_solver::edge_id add_flat_member(skeleton_solver::detail::solver_state& state, skeleton_solver::vector2 at,
                                         clockwise_parent_number clockwise, widdershins_parent_number widdershins);
// A member for each step, whose widdershins parent is the step before's clockwise parent, the last's for the first.
[[nodiscard]] skeleton_solver::detail::wavefront_ring add_walk(skeleton_solver::detail::solver_state& state,
                                                               std::vector<walk_step> const& walk);
// A walk whose steps stand at `positions`, each on the wall of its own number as its clockwise parent.
[[nodiscard]] skeleton_solver::detail::wavefront_ring
add_numbered_walk(skeleton_solver::detail::solver_state& state, std::vector<skeleton_solver::vector2> const& positions);
// The layer at `time` in which every member of `newborn` was born.
[[nodiscard]] skeleton_solver::detail::layer_reading
make_newborn_reading(double time, skeleton_solver::detail::wavefront_ring const& newborn);
// The scene of `ring` in `state`, read at `time` with every member newborn.
[[nodiscard]] flat_scene make_flat_scene(skeleton_solver::detail::solver_state state,
                                         skeleton_solver::detail::wavefront_ring const& ring, double time);
// The scene read at its time with `newborn` as the layer's newborn members.
[[nodiscard]] flat_scene reread_scene(flat_scene scene, skeleton_solver::detail::newborn_ids newborn);
[[nodiscard]] std::vector<flat_wall> make_base_walls();
[[nodiscard]] skeleton_solver::detail::solver_state make_base_state(skeleton_solver::perceptual_floor_length floor);
// a {T1 | B}, m {T2 | T1} and b {B | T2}, of ids 5, 6 and 7, at the three positions.
[[nodiscard]] skeleton_solver::detail::wavefront_ring
add_base_members(skeleton_solver::detail::solver_state& state, std::array<skeleton_solver::vector2, 3> positions);
// The base ring's members, 5 to 7, on y = 2, linked as one ring.
void add_base_ring(skeleton_solver::detail::solver_state& state);
// A walk standing at `corners`, every step on T1 as its clockwise parent, linked as one ring.
void add_linked_corners(skeleton_solver::detail::solver_state& state,
                        std::vector<skeleton_solver::vector2> const& corners);
[[nodiscard]] flat_scene make_base_scene(std::array<skeleton_solver::vector2, 3> positions, double time,
                                         skeleton_solver::perceptual_floor_length floor);
// The base ring: a at P (2, 2), m at M (5, 2) and b at Q (8, 2), at time 1 and the default floor.
[[nodiscard]] flat_scene make_base_line();
// T (0) runs east and B (1) west, both with fronts on y = 2; W1 (2) runs north and W2 (3) south.
[[nodiscard]] skeleton_solver::detail::solver_state
make_ridge_state(skeleton_solver::detail::solver_tolerances tolerances);
// p1 {T | W1} at P (2, 2), q1 {W2 | T} and q2 {B | W2} at Q (8, 2), p2 {W1 | B} at P: one stretch, and no level member.
[[nodiscard]] flat_scene make_ridge_scene();
[[nodiscard]] flat_scene make_ridge_scene_of_older_members();
// Of ids 4 to 7: p1 and p2 older, from (2, 3) and (1, 2), each at (2, 2) at time 1; q1 and q2 newborn at Q (8, 2).
[[nodiscard]] flat_scene make_ridge_scene_with_p_older_and_moved();
// Of ids 4 to 7: p1 older, seeding P's node at (2, 2); q1 and q2 newborn at Q (8, 2); p2 newborn half a floor along.
[[nodiscard]] flat_scene make_ridge_scene_with_newborn_off_seed();
// The base ring's state with a ring of three members, {T1 | B}, {B | T2} and {T2 | T1}, of ids 8, 9 and 10, all at (3,
// 2).
[[nodiscard]] flat_scene make_one_node_scene();
}
