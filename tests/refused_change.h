#pragma once

#include <functional>
#include <string_view>

namespace skeleton_solver_tests
{
struct refused_change
{
    std::string_view name;
    std::function<bool()> apply;
};
}
