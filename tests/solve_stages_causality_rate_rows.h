#pragma once

#include <vector>

namespace skeleton_solver_tests::detail
{
struct causality_row;

[[nodiscard]] std::vector<causality_row> make_rate_rows();
}
