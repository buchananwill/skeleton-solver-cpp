#include "environment_listener.h"

#include "fp_control_register.h"

#include <gtest/gtest.h>

#include <cfenv>
#include <memory>

namespace skeleton_solver_tests
{
void environment_listener::OnTestEnd(testing::TestInfo const& /*info*/)
{
    bool const has_leaked = std::fegetround() != rounding || read_control_register() != control;
    if (has_leaked)
    {
        std::fesetround(rounding);
        write_control_register(control);
        ADD_FAILURE() << "floating-point environment leaked";
    }
}

void add_fp_environment_listener()
{
    testing::UnitTest::GetInstance()->listeners().Append(std::make_unique<environment_listener>().release());
}
}
