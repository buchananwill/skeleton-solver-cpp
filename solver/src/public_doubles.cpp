#include "fp_guard.h"

#include "public_doubles.h"

#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"

#include <span>

namespace skeleton_solver::detail
{
void clear_negative_zero(double& value);
void clear_negative_zeros(vector2& value);
void settle_max_offset(interior_edge& bounded);

void settle_public_doubles(graph& solved)
{
    for (node& settled : solved.nodes)
    {
        clear_negative_zeros(settled.position);
    }
    for (edge& settled : solved.edges)
    {
        clear_negative_zeros(settled.basis);
    }
    for (interior_edge& settled : solved.interior_edges)
    {
        clear_negative_zero(settled.length.value);
        settle_max_offset(settled);
    }
}

void settle_public_doubles(std::span<diagnostic> reports)
{
    for (diagnostic& report : reports)
    {
        if (report.causality)
        {
            clear_negative_zero(report.causality->magnitude);
        }
    }
}

// -0 compares equal to 0, and a NaN to nothing.
void clear_negative_zero(double& value)
{
    if (value == 0)
    {
        value = 0.0;
    }
}

void clear_negative_zeros(vector2& value)
{
    clear_negative_zero(value.x);
    clear_negative_zero(value.y);
}

void settle_max_offset(interior_edge& bounded)
{
    if (!bounded.max_offset)
    {
        return;
    }
    if (bounded.max_offset->value == positive_infinity)
    {
        bounded.max_offset.reset();
        return;
    }
    clear_negative_zero(bounded.max_offset->value);
}
}

#include "fp_guard_end.h"
