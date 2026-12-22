#pragma once

#include <string_view>

namespace skeleton_solver_tests
{
// A hand-written file of the solve index's grammar: a case with no deviation and a case with one.
inline constexpr std::string_view sample_solve_index = R"(skeleton_solve_index 1
upstream 206b78d9c5604c3f42eea67ad9ea30da7d26be00
runtime node 24.6.0 v8 13.6 win32 x64
compiler typescript 5.9.3 3ae902c9
cases 2
case exhibits seed_795 -
case sort regular_27 diff_67
end
)";
}
