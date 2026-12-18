#pragma once

#include "fp_control_register.h"

#include <cfenv>
#include <cstdint>

namespace skeleton_solver_tests
{
struct fp_environment_scope
{
    std::fenv_t saved{};
    std::uint64_t saved_control = read_control_register();

    fp_environment_scope();
    fp_environment_scope(fp_environment_scope const&) = delete;
    fp_environment_scope& operator=(fp_environment_scope const&) = delete;
    ~fp_environment_scope();
};
}
