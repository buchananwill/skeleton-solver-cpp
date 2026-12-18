#pragma once

#include "element_ids.h"

#include <optional>
#include <vector>

namespace skeleton_solver
{
struct loop_map
{
    std::vector<std::optional<node_id>> vertex_to_node; // empty optional: removed
    std::vector<edge_id> edge_to_edge;
    bool reversed{};
};
}
