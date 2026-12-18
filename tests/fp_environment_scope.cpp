#include "fp_environment_scope.h"

#include "fp_control_register.h"

#include <cfenv>

namespace skeleton_solver_tests
{
fp_environment_scope::fp_environment_scope()
{
    std::fegetenv(&saved);
}

fp_environment_scope::~fp_environment_scope()
{
    std::fesetenv(&saved);
    write_control_register((read_control_register() & ~flush_bits) | (saved_control & flush_bits));
}
}
