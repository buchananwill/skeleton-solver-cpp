#pragma once

namespace skeleton_solver::detail
{
// Whether the floating-point environment is one the geometry layer supports: is_fp_environment_supported and the fusion
// probe of every geometry source.
[[nodiscard]] bool is_geometry_environment_supported();
}
