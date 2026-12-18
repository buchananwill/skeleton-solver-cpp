#pragma once

#include "record_reader.h"

#include <skeleton_solver/graph.h>

#include <vector>

namespace skeleton_solver_oracle::detail
{
// What a case file says once for every snapshot.
struct graph_constants
{
    std::vector<double> exterior_weights;
    std::vector<skeleton_solver::loop> loops;
    int num_exterior_nodes{};
};

// The `snapshot` blocks, each whole; `count` of them.
[[nodiscard]] std::vector<skeleton_solver::graph> read_snapshots(record_reader& reader, int count,
                                                                 graph_constants const& constants);
}
