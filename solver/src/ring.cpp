#include "fp_guard.h"

#include "ring.h"

#include "geometry_roles.h"
#include "segment.h"
#include "skeleton_solver/vector2.h"

#include <cstddef>
#include <span>

namespace skeleton_solver::detail
{
std::size_t get_previous_index(std::size_t index, ring_size count)
{
    return (index + count.value - 1) % count.value;
}

std::size_t get_next_index(std::size_t index, ring_size count)
{
    return (index + 1) % count.value;
}

segment get_ring_edge(std::span<vector2 const> ring, std::size_t index)
{
    return segment{.start = segment_start{ring[index]},
                   .end = segment_end{ring[get_next_index(index, ring_size{ring.size()})]}};
}
}

#include "fp_guard_end.h"
