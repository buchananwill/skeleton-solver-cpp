#include "fp_guard.h"

#include "skeleton_solver/normalisation_conversions.h"

#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/vector2.h"
#include "vector_math.h"

namespace skeleton_solver
{
namespace detail
{
SKELETON_SOLVER_DEFINE_FUSION_PROBE(normalisation_conversions_avoids_fusion)
}

vector2 normalise_position(normalisation across, vector2 caller_position)
{
    return detail::scale(detail::subtract(caller_position, across.centre),
                         detail::scale_factor{across.to_unit_scale.value});
}

vector2 denormalise_position(normalisation across, vector2 unit_position)
{
    return detail::add(detail::scale(unit_position, detail::scale_factor{across.from_unit_scale.value}), across.centre);
}

double normalise_length(normalisation across, double caller_length)
{
    return caller_length * across.to_unit_scale.value;
}

double denormalise_length(normalisation across, double unit_length)
{
    return unit_length * across.from_unit_scale.value;
}

double normalise_area(normalisation across, double caller_area)
{
    return caller_area * across.to_unit_scale.value * across.to_unit_scale.value;
}

double denormalise_area(normalisation across, double unit_area)
{
    return unit_area * across.from_unit_scale.value * across.from_unit_scale.value;
}
}

#include "fp_guard_end.h"
