#include "case_solve.h"

#include "boundary_checks.h"

#include <skeleton_solver/hole.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <skeleton_solver_oracle/case_record.h>
#include <span>
#include <vector>

namespace skeleton_solver_tests
{
skeleton_solver::stepped_solve_outcome solve_case(skeleton_solver_oracle::case_input const& input)
{
    std::vector<skeleton_solver::hole> const holes = detail::list_case_holes(input);
    return skeleton_solver::solve_skeleton_stepped(input.loops.front().vertices,
                                                   detail::make_case_options(input, holes));
}

namespace detail
{
std::vector<skeleton_solver::hole> list_case_holes(skeleton_solver_oracle::case_input const& input)
{
    std::vector<skeleton_solver::hole> holes;
    for (std::size_t at = 1; at < input.loops.size(); ++at)
    {
        holes.push_back({.vertices = input.loops[at].vertices, .weights = view_weights(input.loops[at])});
    }
    return holes;
}

skeleton_solver::solve_options make_case_options(skeleton_solver_oracle::case_input const& input,
                                                 std::span<skeleton_solver::hole const> holes)
{
    return skeleton_solver::solve_options{.weights = view_weights(input.loops.front()),
                                          .holes = holes,
                                          .perceptual_floor = input.perceptual_floor,
                                          .noise_floor = input.noise_floor,
                                          .winding = input.winding};
}
}
}
