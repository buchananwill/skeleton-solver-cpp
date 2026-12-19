#pragma once

#include "causality_states.h"
#include "solver_state.h"

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <vector>

// The scenes of the causality rows, each the square (0, 0), (0, 2), (2, 2), (2, 0) with weights 1 unless it says
// otherwise; its first interior node is node 4 and its first interior edge is edge 4.
namespace skeleton_solver_tests::detail
{
using travel_end = skeleton_solver::strong_value<struct travel_end_tag, skeleton_solver::vector2>;

// Node 4 at (0.5, 1) to node 5 at (target_x, 1.5), both dated by wall 0, along (0, 1).
[[nodiscard]] skeleton_solver::detail::solver_state make_offset_scene(double target_x);
// Node 4 at (0.5, 1) dated by wall 0, node 5 at (1.25, 1.5) dated first by wall 2 of weight 2, whose edge 5 enters it
// before edge 4 does: in distances the target is later, in times it is earlier.
[[nodiscard]] skeleton_solver::detail::solver_state make_weighted_offset_scene();
// Node 4 at (0.5, 1) dated by wall 0 to the exterior node 2, along (1, 0).
[[nodiscard]] skeleton_solver::detail::solver_state make_exterior_target_scene();
// Exterior node 0 to node 4 at (x, 1), dated by wall 0, along (1, 0), with the weights given to the walls.
[[nodiscard]] skeleton_solver::detail::solver_state make_clearance_scene(double x, std::vector<double> weights);
// The outline (0, 0) to (6, 6) and a hole (2, 2) to (4, 4), and node 8 at (3, 3.5) dated by wall 0 from node 0.
[[nodiscard]] skeleton_solver::detail::solver_state make_holed_clearance_scene();
// Node 4 at (0.5, 1.25) to node 5 at `end`, dated by wall 0, along `basis`.
[[nodiscard]] skeleton_solver::detail::solver_state make_direction_scene(travel_end end,
                                                                         skeleton_solver::vector2 basis);
// Edge 4 from exterior node 0 with no target, between the walls given, along `basis`.
[[nodiscard]] skeleton_solver::detail::solver_state make_rate_scene(arc_parents between,
                                                                    skeleton_solver::vector2 basis);
// Rate edges 4 and 8, offset edge 5, direction edge 6 and, by clearance, node 8, in the one graph.
[[nodiscard]] skeleton_solver::detail::solver_state make_all_oracles_scene();
}
