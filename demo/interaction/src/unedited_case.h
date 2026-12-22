#pragma once

namespace skeleton_solver_demo
{
struct session;

namespace detail
{
// Whether a case is opened and its history stands at its first state with no preview (demo 11).
[[nodiscard]] bool is_unedited_case(session const& shown);
}
}
