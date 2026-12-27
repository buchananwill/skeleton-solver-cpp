#pragma once

#include "element_ids.h"
#include "graph.h"
#include "strong_value.h"

#include <functional>
#include <optional>

namespace skeleton_solver
{
using min_edge_length = strong_value<struct min_edge_length_tag, double>;
using same_run_predicate = std::function<bool(exterior_id, exterior_id)>; // empty: never merge

struct strip_options
{
    offset_time depth;
    std::optional<skeleton_solver::min_edge_length> min_edge_length;
    same_run_predicate same_run;
};
}
