#include "fp_guard.h"

#include "geometry_environment.h"

#include "fp_environment.h"
#include "geometry_fusion_probe.h"

namespace skeleton_solver::detail
{
bool is_geometry_environment_supported()
{
    bool const sources_avoid_fusion = direction_angle_avoids_fusion() && geometry_measures_avoids_fusion()
                                      && face_clipping_avoids_fusion() && tile_union_avoids_fusion();
    return is_fp_environment_supported() && sources_avoid_fusion;
}
}

#include "fp_guard_end.h"
