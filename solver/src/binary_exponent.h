#pragma once

namespace skeleton_solver::detail
{
[[nodiscard]] int nearest_exponent(double side); // normalisation.ts: Math.round(Math.log2(side))
[[nodiscard]] double power_of_two(int exponent); // normalisation.ts: 2 ** exponent
}
