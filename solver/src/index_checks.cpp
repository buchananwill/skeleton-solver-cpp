#include "fp_guard.h"

#include "index_checks.h"

#include <cstddef>

namespace skeleton_solver::detail
{
bool is_index_in(int index, std::size_t count)
{
    return index >= 0 && static_cast<std::size_t>(index) < count;
}

bool is_count_at_most(int count, std::size_t limit)
{
    return count >= 0 && static_cast<std::size_t>(count) <= limit;
}
}

#include "fp_guard_end.h"
