#pragma once

// One probe for each geometry source that does floating-point arithmetic, as fusion_probe.h does for core's, joined in
// is_geometry_environment_supported.
namespace skeleton_solver::detail
{
[[nodiscard]] bool direction_angle_avoids_fusion();
[[nodiscard]] bool geometry_measures_avoids_fusion();
[[nodiscard]] bool face_clipping_avoids_fusion();
[[nodiscard]] bool tile_union_avoids_fusion();
}
