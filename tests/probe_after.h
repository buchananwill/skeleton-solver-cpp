#pragma once

#include <functional>

namespace skeleton_solver_tests
{
struct probe_result;

namespace detail
{
enum class probed_layer { core, geometry };

// Makes the change inside a scope that restores the floating-point environment, and reports whether the change took and
// whether the layer named supports the environment after it.
[[nodiscard]] probe_result probe_after(std::function<bool()> const& change, probed_layer layer);
}
}
