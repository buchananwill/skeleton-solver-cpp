#pragma once

#include "geometry_roles.h"
#include "skeleton_solver/strong_value.h"

namespace skeleton_solver::detail
{
using arrival_distance = strong_value<struct arrival_distance_tag, double>;

// collision-helpers.ts Arrival, less its budget.
struct arrival
{
    arrival_distance distance;
    edge_weight weight;
};
}
