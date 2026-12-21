#include "fp_guard.h"

#include "vector_finiteness.h"

#include "number_semantics.h"
#include "skeleton_solver/vector2.h"

namespace skeleton_solver::detail
{
bool is_vector_finite(vector2 vector)
{
    return is_finite(vector.x) && is_finite(vector.y);
}
}

#include "fp_guard_end.h"
