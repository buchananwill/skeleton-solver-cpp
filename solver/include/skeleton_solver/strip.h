#pragma once

#include "element_ids.h"
#include "strong_value.h"
#include "vector2.h"

#include <vector>

namespace skeleton_solver
{
using strip_index = strong_value<struct strip_index_tag, int>;
using strip_boundary = strong_value<struct strip_boundary_tag, std::vector<vector2>>; // clockwise; empty: no area
using strip_wall_path = strong_value<struct strip_wall_path_tag, std::vector<vector2>>;

struct strip
{
    std::vector<exterior_id> supporting_walls; // in boundary order
    std::vector<double> supporting_weights;    // the graph's exterior weight of each, copied
    strip_boundary boundary;
    std::vector<std::vector<vector2>> holes; // counter-clockwise
    strip_wall_path wall_path;
};
}
