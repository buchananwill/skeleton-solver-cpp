#pragma once

#include "geometry_roles.h"

namespace skeleton_solver::detail
{
// An upstream (a, b) or (from, to).
struct segment
{
    segment_start start;
    segment_end end;
};
}
