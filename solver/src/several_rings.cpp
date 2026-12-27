#include "fp_guard.h"

#include "several_rings.h"

#include "wavefront_member.h"

#include <span>

namespace skeleton_solver::detail
{
bool has_several_rings(std::span<wavefront_ring const> rings)
{
    return rings.size() > 1;
}
}

#include "fp_guard_end.h"
