#pragma once

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <functional>
#include <skeleton_solver_demo/scene.h>
#include <vector>

namespace skeleton_solver_tests::detail
{
using point_change = std::function<skeleton_solver::vector2(skeleton_solver::vector2)>;

// The square from (0, 0) to (4, 4), by the spec's worked example, solved by hand in two steps. Its centre is node 4 and
// its interior edges are 4 to 7: one reaches the centre in step 0, one in step 1, one never, and one is culled.
[[nodiscard]] skeleton_solver_demo::scene make_square_scene();
[[nodiscard]] skeleton_solver_demo::scene make_refused_scene(std::vector<std::vector<skeleton_solver::vector2>> loops,
                                                             skeleton_solver::input_refusal refusal);
// The result of a scene that was solved.
[[nodiscard]] skeleton_solver::stepped_solve_result& get_stepped(skeleton_solver_demo::scene& drawn);
// Every input vertex and node of the scene, changed.
void change_points(skeleton_solver_demo::scene& drawn, point_change const& change);
}
