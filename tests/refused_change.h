#pragma once

#include <array>
#include <functional>
#include <string_view>

namespace skeleton_solver_tests
{
struct refused_change
{
    std::string_view name;
    std::function<bool()> apply;
};

namespace detail
{
// Each non-default rounding mode and flush mode, to be applied inside an fp_environment_scope.
[[nodiscard]] std::array<refused_change, 5> make_refused_changes();
}
}
