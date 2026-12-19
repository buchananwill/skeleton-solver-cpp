#pragma once

#include "probe_result.h"

#include <functional>

namespace skeleton_solver_tests::detail
{
// Makes the change inside a scope that restores the floating-point environment, and reports whether the change took and
// whether the environment is supported after it.
[[nodiscard]] probe_result probe_after(std::function<bool()> const& change);
}
