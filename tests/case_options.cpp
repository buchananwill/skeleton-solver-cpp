#include "case_options.h"

#include <skeleton_solver/hole.h>
#include <skeleton_solver/solve_options.h>

#include <algorithm>
#include <iterator>
#include <ranges>
#include <skeleton_solver_oracle/case_record.h>
#include <span>
#include <vector>

namespace skeleton_solver_tests::detail
{
std::span<double const> view_weights(skeleton_solver_oracle::case_loop const& given)
{
    return given.weights ? std::span<double const>{*given.weights} : std::span<double const>{};
}

std::vector<skeleton_solver::hole> list_case_holes(skeleton_solver_oracle::case_input const& input)
{
    std::vector<skeleton_solver::hole> holes;
    std::ranges::transform(input.loops | std::views::drop(1), std::back_inserter(holes),
                           [](skeleton_solver_oracle::case_loop const& given) {
                               return skeleton_solver::hole{.vertices = given.vertices, .weights = view_weights(given)};
                           });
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
