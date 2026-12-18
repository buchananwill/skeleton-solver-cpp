#pragma once

#include "element_ids.h"
#include "strong_value.h"
#include "vector2.h"

#include <optional>
#include <vector>

namespace skeleton_solver
{
using incoming_edge_ids = strong_value<struct incoming_edge_ids_tag, std::vector<edge_id>>;
using outgoing_edge_ids = strong_value<struct outgoing_edge_ids_tag, std::vector<edge_id>>;
using clockwise_parent_id = strong_value<struct clockwise_parent_id_tag, edge_id>;
using widdershins_parent_id = strong_value<struct widdershins_parent_id_tag, edge_id>;
using length = strong_value<struct length_tag, double>;
using offset_time = strong_value<struct offset_time_tag, double>;

struct node // its id is its index
{
    vector2 position;
    incoming_edge_ids in_edges;
    outgoing_edge_ids out_edges;
};

struct edge // its id is its index
{
    node_id source{};
    std::optional<node_id> target;
    vector2 basis;
};

struct interior_edge
{
    skeleton_solver::edge_id edge_id{};
    clockwise_parent_id clockwise_parent{};
    widdershins_parent_id widdershins_parent{};
    skeleton_solver::length length{};
    std::optional<offset_time> max_offset;
    bool culled{};
};

struct loop
{
    exterior_id start{};
    int count{};
};

struct graph
{
    std::vector<node> nodes;
    std::vector<edge> edges;
    std::vector<interior_edge> interior_edges;
    std::vector<double> exterior_weights;
    std::vector<loop> loops; // 0 is the outline
    int num_exterior_nodes{};
};
}
