#include "solve_stages_scan_2072.h"

#include "solve_stages_checks.h"

#include <skeleton_solver/hole.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <array>
#include <optional>

namespace skeleton_solver_tests::detail
{
skeleton_solver::stepped_solve_outcome solve_scan_2072()
{
    std::array<skeleton_solver::vector2, 5> const outline{
        point(7.108288621672421, 1.9453672571314689), point(3.2915024262672876, -7.079706980319254),
        point(-5.750244261190172, -6.890872860257991), point(-6.727647993080648, 2.79872335599528),
        point(1.2218056626068836, 6.582437114527187)};
    std::array<double, 5> const outline_weights{1.4381210565567017, 0.8658320426940918, 0.7224257707595825,
                                                1.414079138636589, 1.1219491004943847};
    std::array<skeleton_solver::vector2, 5> const hole_vertices{
        point(1.593180589992278, 1.0207679519623813), point(-0.007938227433104295, 2.2532808145157928),
        point(-1.8772115713200899, 1.7036353763071446), point(-1.173400201958462, -0.23584290899523874),
        point(0.2416304089946294, 0.001883064593767303)};
    std::array<double, 5> const hole_weights{0.9095952033996582, 1.3304032325744628, 0.7432049751281737,
                                             1.4137902498245238, 0.7137252807617187};
    std::array<skeleton_solver::hole, 1> const holes{{{.vertices = hole_vertices, .weights = hole_weights}}};
    return skeleton_solver::solve_skeleton_stepped(
        outline, skeleton_solver::solve_options{.weights = outline_weights,
                                                .holes = holes,
                                                .perceptual_floor = std::nullopt,
                                                .noise_floor = std::nullopt,
                                                .winding = skeleton_solver::winding_policy::normalise});
}
}
