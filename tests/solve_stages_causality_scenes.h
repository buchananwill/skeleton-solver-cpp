#pragma once

#include <skeleton_solver/graph.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <vector>

// The scenes of the causality rows, each the square (0, 0), (0, 2), (2, 2), (2, 0) with weights 1 unless it says
// otherwise; its first interior node is node 4 and its first interior edge is edge 4.
namespace skeleton_solver_tests::detail
{
using travel_end = skeleton_solver::strong_value<struct travel_end_tag, skeleton_solver::vector2>;

// Node 4 at (0.5, 1) to node 5 at (target_x, 1.25), both dated by wall 0, along (0, 1).
// For 0 <= target_x <= 0.75 only offset can report.
[[nodiscard]] skeleton_solver::graph make_offset_scene(double target_x);
// Node 4 at (0.5, 1) dated by wall 0, node 5 at (1.25, 1.5) dated first by wall 2 of weight 2, whose edge 5 enters it
// before edge 4 does: in distances the target is later, in times it is earlier.
[[nodiscard]] skeleton_solver::graph make_weighted_offset_scene();
// Node 4 at (0.5, 1) dated by wall 0 to the exterior node 2, along (1, 0).
[[nodiscard]] skeleton_solver::graph make_exterior_target_scene();
// Exterior node 0 to node 4 at (x, 1), dated by wall 0, along (1, 0), with the weights given to the walls.
[[nodiscard]] skeleton_solver::graph make_corner_run_scene(double x, std::vector<double> weights);
// The outline (0, 0) to (6, 6) and a hole (2, 2) to (4, 4), and node 8 at (3, 3.5) dated by wall 0 from node 0.
[[nodiscard]] skeleton_solver::graph make_holed_clearance_scene();
// Node 4 at (0.5, 1.25) to node 5 at `end`, dated by wall 0, along `basis`.
[[nodiscard]] skeleton_solver::graph make_direction_scene(travel_end end, skeleton_solver::vector2 basis);
// Untargeted edge 4 from vertex 0.
[[nodiscard]] skeleton_solver::graph make_rate_scene(skeleton_solver::clockwise_parent_id clockwise,
                                                     skeleton_solver::widdershins_parent_id widdershins,
                                                     skeleton_solver::vector2 basis);
// Rate edges 4 and 8, offset edge 5, direction edge 6 and, by clearance, node 8, in the one graph.
[[nodiscard]] skeleton_solver::graph make_all_oracles_scene();
// Node 4 at (0.5, 1) dated by wall 0 as the source of edge 4, which has no target.
[[nodiscard]] skeleton_solver::graph make_untargeted_scene();
// Node 4 at (0.5, 1) dated by wall 0 to node 5 at (0.4, 1.5), which has no in-edge and so no date; the edge runs
// forwards and the offset it would show if node 5 were dated at 0 is a violation.
[[nodiscard]] skeleton_solver::graph make_undated_target_scene();
// Node 4 at (0.5, 1) dated by wall 0 as the source of edge 4, whose target is node 99, which does not exist.
[[nodiscard]] skeleton_solver::graph make_target_past_table_scene();
// Edge 4 from node 99, which does not exist, to node 4 at (0.5, 1.5), dated by wall 0.
// A target past the node table, a bisector with no target and a node with no date.
[[nodiscard]] skeleton_solver::graph make_every_absent_element_scene();
[[nodiscard]] skeleton_solver::graph make_source_past_table_scene();
}
