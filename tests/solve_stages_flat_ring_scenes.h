#pragma once

#include "flat_rings.h"
#include "geometry_roles.h"
#include "solve_stages_flat_ring_states.h"
#include "solve_stages_layer_link_states.h"
#include "solver_state.h"
#include "step_failure.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <utility>
#include <vector>

// The hand-built rings that only flatRingVerdict's rows read, on the states of solve_stages_flat_ring_states.
namespace skeleton_solver_tests::detail
{
// The floor of the tilted rows, whose resolution, the square root of two times it, is about 0.01414.
inline constexpr skeleton_solver::perceptual_floor_length tilted_floor{1e-2};

[[nodiscard]] flat_scene make_rotated_base_line();
[[nodiscard]] flat_scene make_two_cuts_scene();
[[nodiscard]] flat_scene make_tilted_segment_scene(skeleton_solver::vector2 front_through);
[[nodiscard]] flat_scene make_cover_count_scene();
[[nodiscard]] flat_scene make_same_way_scene();
[[nodiscard]] flat_scene make_not_antiparallel_scene();
[[nodiscard]] flat_scene make_not_antiparallel_then_same_way_scene();
[[nodiscard]] flat_scene make_tour_scene(std::array<skeleton_solver::vector2, 4> nodes);
[[nodiscard]] flat_scene make_chain_scene(std::array<skeleton_solver::vector2, 4> nodes);
[[nodiscard]] flat_scene make_cycle_scene();
[[nodiscard]] flat_scene make_l_scene(skeleton_solver::vector2 q, skeleton_solver::vector2 r);
[[nodiscard]] flat_scene make_bent_line_scene(std::array<skeleton_solver::vector2, 3> nodes,
                                              skeleton_solver::detail::wall_basis first_basis,
                                              skeleton_solver::detail::wall_basis second_basis);
[[nodiscard]] flat_scene
make_level_scene(skeleton_solver::vector2 at,
                 std::vector<std::pair<clockwise_parent_number, widdershins_parent_number>> const& extra_walls);
[[nodiscard]] flat_scene make_old_level_scene();
[[nodiscard]] flat_scene make_old_level_on_one_node_scene();
[[nodiscard]] flat_scene make_doubled_pair_count_scene();
[[nodiscard]] flat_scene make_off_stretch_before_old_scene();
[[nodiscard]] flat_scene make_doubled_after_off_stretch_scene();
[[nodiscard]] flat_scene make_bar_scene(double length, skeleton_solver::perceptual_floor_length floor);
[[nodiscard]] flat_scene make_pair_scene(skeleton_solver::detail::solver_tolerances tolerances);
[[nodiscard]] flat_scene make_pair_at_nan_floor_scene();
// ringPolygonAt is the polygon flatRingVerdict reads when none is passed in.
[[nodiscard]] skeleton_solver::detail::step_result<skeleton_solver::detail::flat_ring_plan>
read_verdict(flat_scene const& scene);
}
