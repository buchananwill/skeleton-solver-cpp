#pragma once

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <skeleton_solver_oracle/read_result.h>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
using skeleton_solver::strong_value;

using clockwise_neighbour = strong_value<struct clockwise_neighbour_tag, skeleton_solver::edge_id>;
using widdershins_neighbour = strong_value<struct widdershins_neighbour_tag, skeleton_solver::edge_id>;

struct wavefront_link
{
    std::optional<clockwise_neighbour> clockwise;
    std::optional<widdershins_neighbour> widdershins;
};

struct boundary // unit space, whole after its block
{
    std::vector<std::vector<skeleton_solver::edge_id>> inputs;
    std::vector<skeleton_solver::vector2> positions;                      // by node id
    std::vector<std::optional<skeleton_solver::offset_time>> max_offsets; // by interior edge, from the first
    std::vector<bool> accepted;                                           // by id, below the accepted count
    std::vector<wavefront_link> links;                                    // by interior edge, from the first
};

struct trace
{
    int num_exterior_edges{};
    std::vector<boundary> boundaries;
};

[[nodiscard]] read_result<trace> read_trace(std::string_view text);
}
