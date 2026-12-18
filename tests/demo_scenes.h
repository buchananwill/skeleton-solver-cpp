#pragma once

#include <skeleton_solver/vector2.h>

#include <functional>
#include <vector>

namespace skeleton_solver
{
struct input_refusal;
struct stepped_solve_result;
}

namespace skeleton_solver_demo
{
struct scene;
}

namespace skeleton_solver_tests::detail
{
struct drawn_page;

using point_change = std::function<skeleton_solver::vector2(skeleton_solver::vector2)>;

// From (0, 0) to (4, 4), the square of the spec's worked example.
[[nodiscard]] std::vector<skeleton_solver::vector2> make_square_loop();
// That square solved by hand in two steps, so that of its interior edges, 4 to 7, one reaches the centre, node 4, in
// each step, one never does and one is culled.
[[nodiscard]] skeleton_solver_demo::scene make_square_scene();
[[nodiscard]] skeleton_solver_demo::scene make_refused_scene(std::vector<std::vector<skeleton_solver::vector2>> loops,
                                                             skeleton_solver::input_refusal refusal);
[[nodiscard]] skeleton_solver::stepped_solve_result& get_stepped(skeleton_solver_demo::scene& drawn);
void change_points(skeleton_solver_demo::scene& drawn, point_change const& change);
[[nodiscard]] drawn_page draw_page(skeleton_solver_demo::scene const& drawn);
}
