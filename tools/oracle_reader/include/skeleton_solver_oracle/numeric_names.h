#pragma once

#include <skeleton_solver/strong_value.h>

#include <string>

namespace skeleton_solver_oracle
{
using skeleton_solver::strong_value;

// The two names that tell one file of tests/oracle/numeric from another.
using primitive_name = strong_value<struct primitive_name_tag, std::string>;
using group_name = strong_value<struct group_name_tag, std::string>;
}
