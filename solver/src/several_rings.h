#pragma once

#include "wavefront_member.h"

#include <span>

// algorithm-complex-cases.ts: `rings.length > 1`, the test that parts a step of several rings from a step of one.
namespace skeleton_solver::detail
{
[[nodiscard]] bool has_several_rings(std::span<wavefront_ring const> rings);
}
