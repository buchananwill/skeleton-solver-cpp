#include "fp_guard.h"

#include "graph_denormalisation.h"

#include "skeleton_solver/graph.h"
#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/normalisation_conversions.h"

namespace skeleton_solver::detail
{
void denormalise_graph(graph& solved, normalisation across)
{
    for (node& moved : solved.nodes)
    {
        moved.position = denormalise_position(across, moved.position);
    }
    for (interior_edge& scaled : solved.interior_edges)
    {
        if (scaled.max_offset)
        {
            scaled.max_offset = offset_time{denormalise_length(across, scaled.max_offset->value)};
        }
    }
}
}

#include "fp_guard_end.h"
