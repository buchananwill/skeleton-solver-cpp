#pragma once

#include <skeleton_solver/strong_value.h>

namespace skeleton_solver_tests
{
struct change_applied_tag;
struct environment_supported_tag;

using change_applied = skeleton_solver::strong_value<change_applied_tag, bool>;
using environment_supported = skeleton_solver::strong_value<environment_supported_tag, bool>;

struct probe_result
{
    change_applied changed;
    environment_supported supported;
};
}
