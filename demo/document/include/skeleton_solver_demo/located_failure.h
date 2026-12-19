#pragma once

#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>

namespace skeleton_solver_demo
{
struct failure_position
{
    std::string path;
    int line{}; // from 1; 0: the file as a whole
};

// The failure of a file's text, whose message is `<path>:<line>: <fault>`.
[[nodiscard]] source_failure make_located_failure(failure_position const& position, std::string_view fault);
}
