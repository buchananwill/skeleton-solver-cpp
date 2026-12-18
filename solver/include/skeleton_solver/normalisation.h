#pragma once

#include "strong_value.h"
#include "vector2.h"

namespace skeleton_solver
{
using to_unit_factor = strong_value<struct to_unit_factor_tag, double>;
using from_unit_factor = strong_value<struct from_unit_factor_tag, double>;

struct normalisation
{
    vector2 centre;
    to_unit_factor to_unit_scale{1};
    from_unit_factor from_unit_scale{1};
    bool degenerate_extent{};
};
}
