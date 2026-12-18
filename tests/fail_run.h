#pragma once

#include <string_view>

namespace skeleton_solver_tests
{
// Stops the whole test program, for a fault of the harness that no one test can report.
[[noreturn]] void fail_run(std::string_view reason);
}
