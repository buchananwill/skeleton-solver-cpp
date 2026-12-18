#pragma once

#include "geometry_roles.h"

namespace skeleton_solver::detail
{
// types.ts RayProjection; makeRay is its brace.
struct ray
{
    ray_source source;
    ray_basis basis;
};
}
