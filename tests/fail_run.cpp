#include "fail_run.h"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace skeleton_solver_tests
{
void fail_run(std::string_view reason)
{
    std::cerr << "skeleton_solver_tests: " << reason << '\n';
    std::abort();
}
}
