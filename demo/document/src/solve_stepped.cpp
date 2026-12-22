#include <skeleton_solver/hole.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <algorithm>
#include <iterator>
#include <ranges>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/solve_stepped.h>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
// A loop as the library reads it, the outline or a hole, viewing the loop's own numbers.
[[nodiscard]] skeleton_solver::hole view_loop(input_loop const& loop);
}

skeleton_solver::stepped_solve_outcome solve_stepped(solve_input const& input)
{
    skeleton_solver::hole const outline =
        input.loops.empty() ? skeleton_solver::hole{} : detail::view_loop(input.loops.front());
    std::vector<skeleton_solver::hole> holes;
    std::ranges::transform(input.loops | std::views::drop(1), std::back_inserter(holes), detail::view_loop);
    return skeleton_solver::solve_skeleton_stepped(outline.vertices, {.weights = outline.weights,
                                                                      .holes = holes,
                                                                      .perceptual_floor = input.perceptual_floor,
                                                                      .noise_floor = input.noise_floor,
                                                                      .winding = input.winding});
}

namespace detail
{
skeleton_solver::hole view_loop(input_loop const& loop)
{
    return {.vertices = loop.vertices, .weights = loop.weights};
}
}
}
