#pragma once

#include <skeleton_solver/input_refusal.h>

#include <string>

namespace skeleton_solver_tests::detail
{
// A deviation's row group and the refusal it gives in upstream's place.
struct deviation
{
    std::string group;
    skeleton_solver::input_refusal refusal;
};
}
