#include "fp_guard.h"

#include "geometry_environment.h"

#include "fp_environment.h"
#include "geometry_fusion_probe.h"

namespace skeleton_solver::detail
{
bool is_geometry_environment_supported()
{
    return is_fp_environment_supported() && geometry_measures_avoids_fusion();
}
}

#include "fp_guard_end.h"
