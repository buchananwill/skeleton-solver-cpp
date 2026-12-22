#include "recorded_reading.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <limits>

namespace skeleton_solver_oracle::detail
{
void read_recorded_graph(skeleton_solver::graph& recorded);
void read_recorded_max_offset(skeleton_solver::interior_edge& recorded);
void read_recorded_point(skeleton_solver::vector2& recorded);
void read_recorded_number(double& recorded);

skeleton_solver::stepped_solve_result read_recorded_result(skeleton_solver::stepped_solve_result recorded)
{
    for (skeleton_solver::graph& snapshot : recorded.snapshots)
    {
        read_recorded_graph(snapshot);
    }
    read_recorded_graph(recorded.result.graph);
    for (skeleton_solver::diagnostic& report : recorded.result.diagnostics)
    {
        if (report.causality)
        {
            read_recorded_number(report.causality->magnitude);
        }
    }
    return recorded;
}

void read_recorded_graph(skeleton_solver::graph& recorded)
{
    for (skeleton_solver::node& held : recorded.nodes)
    {
        read_recorded_point(held.position);
    }
    for (skeleton_solver::edge& held : recorded.edges)
    {
        read_recorded_point(held.basis);
    }
    for (skeleton_solver::interior_edge& held : recorded.interior_edges)
    {
        read_recorded_number(held.length.value);
        read_recorded_max_offset(held);
    }
}

void read_recorded_max_offset(skeleton_solver::interior_edge& recorded)
{
    if (!recorded.max_offset)
    {
        return;
    }
    if (recorded.max_offset->value == std::numeric_limits<double>::infinity())
    {
        recorded.max_offset.reset();
        return;
    }
    read_recorded_number(recorded.max_offset->value);
}

void read_recorded_point(skeleton_solver::vector2& recorded)
{
    read_recorded_number(recorded.x);
    read_recorded_number(recorded.y);
}

// -0 compares equal to 0, and a NaN to nothing.
void read_recorded_number(double& recorded)
{
    if (recorded == 0)
    {
        recorded = 0.0;
    }
}
}
