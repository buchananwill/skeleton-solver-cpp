#pragma once

#include <skeleton_solver_oracle/read_fault.h>
#include <variant>

namespace skeleton_solver_oracle
{
struct read_failure
{
    read_fault fault{};
    int line{}; // from 1; 0: the file as a whole
};

template <typename Value>
using read_result = std::variant<Value, read_failure>;
}
