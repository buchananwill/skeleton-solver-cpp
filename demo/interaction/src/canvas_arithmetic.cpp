#include "canvas_arithmetic.h"

#include <array>
#include <cmath>
#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo::detail
{
// Halving the ends keeps their difference finite however far apart they are.
line_share get_share(std::array<double, 2> ends, double at)
{
    double const first_half = ends[0] / 2;
    return line_share{(at / 2 - first_half) / (ends[1] / 2 - first_half)};
}

// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
double get_weighted_mean(std::array<double, 2> ends, line_share share)
{
    return std::fma(share.value, ends[1], (1 - share.value) * ends[0]);
}

// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
double get_dot_product(canvas_point first, canvas_point second)
{
    return std::fma(first.x, second.x, first.y * second.y);
}

// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
canvas_point get_point_along(canvas_point from, canvas_direction direction, double distance)
{
    return {.x = std::fma(direction.value.x, distance, from.x), .y = std::fma(direction.value.y, distance, from.y)};
}
}
