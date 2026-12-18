#pragma once

#include "element_ids.h"

#include <optional>
#include <string>
#include <variant>

namespace skeleton_solver
{
enum class diagnostic_kind {
    winding_normalised,
    vertices_canonicalised,
    step_failure,
    unresolved_edges,
    coaxial_completion,
    causality_violation,
    simultaneous_across_rings,
    multi_ring_step_refused,
    holed_topology_violation,
    holed_equal_time_violation,
    holed_time_order_violation,
    holed_planarity_violation,
    holed_unculled_self_loop,
};

enum class causality_oracle { offset, clearance, direction, rate };

struct causality_detail
{
    causality_oracle oracle{};
    std::variant<edge_id, node_id> element_id; // a node for clearance, an interior edge otherwise
    double magnitude{};                        // unit space
};

struct diagnostic
{
    diagnostic_kind kind{};
    std::string detail; // for people; not a contract
    std::optional<causality_detail> causality;
};
}
