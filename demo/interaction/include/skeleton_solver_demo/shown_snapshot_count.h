#pragma once

#include <cstddef>
#include <optional>

namespace skeleton_solver_demo
{
struct session;
}

namespace skeleton_solver_demo::detail
{
// Nothing where no outcome is shown; a refusal has no snapshots.
[[nodiscard]] std::optional<std::size_t> get_shown_snapshot_count(session const& shown);
}
