#pragma once

#include "strong_value.h"
#include "vector2.h"

#include <optional>
#include <vector>

namespace skeleton_solver
{
using canonical_vertex_index = strong_value<struct canonical_vertex_index_tag, int>;
using removed_vertex_count = strong_value<struct removed_vertex_count_tag, int>;
using pinned_vertex_count = strong_value<struct pinned_vertex_count_tag, int>;
using pinned_under_floor_count = strong_value<struct pinned_under_floor_count_tag, int>;

struct canonical_polygon
{
    std::vector<vector2> vertices; // the survivors, in input order
    removed_vertex_count removed{};
    double max_deviation{};                                         // the largest discarded; 0 when none
    std::vector<std::optional<canonical_vertex_index>> index_remap; // by input vertex; empty optional: removed
    pinned_vertex_count pinned{};
    pinned_under_floor_count pinned_under_floor{};
};
}
