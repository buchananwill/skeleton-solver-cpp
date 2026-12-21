#pragma once

namespace skeleton_solver
{
struct geometry_error;
enum class geometry_error_kind;

namespace detail
{
// The kind with its one fixed sentence.
[[nodiscard]] geometry_error make_geometry_error(geometry_error_kind kind);
}
}
