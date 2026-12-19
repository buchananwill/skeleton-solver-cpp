#pragma once

#include "skeleton_solver/geometry_error.h"

namespace skeleton_solver::detail
{
// The kind with its one fixed sentence.
[[nodiscard]] geometry_error make_geometry_error(geometry_error_kind kind);
}
