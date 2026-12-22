#pragma once

#include <cstddef>

namespace skeleton_solver_demo
{
struct edit_history;

namespace detail
{
// The state the history stands at: a current that has strayed past the end names the last state.
[[nodiscard]] std::size_t get_current_slot(edit_history const& history);
}
}
