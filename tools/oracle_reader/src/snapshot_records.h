#pragma once

#include <skeleton_solver/graph.h>

#include <vector>

namespace skeleton_solver_oracle::detail
{
class record_reader;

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
