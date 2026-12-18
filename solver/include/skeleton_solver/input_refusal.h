#pragma once

#include "strong_value.h"

#include <optional>
#include <string>
#include <variant>

namespace skeleton_solver
{
enum class refusal_kind {
    too_few_vertices,
    non_finite_vertex,
    weight_count,
    weight_not_finite_positive,
    weight_ratio,
    weight_change_without_corner,
    mis_wound_loop,
    loop_conflict,
    self_intersecting, // not upstream's, nor are those below
    outline_touches_itself,
    outline_without_area,
    invalid_option,
    input_too_large,
    unsupported_floating_point_environment,
    extent_out_of_range,
};

using loop_index = strong_value<struct loop_index_tag, int>;
using input_vertex_index = strong_value<struct input_vertex_index_tag, int>;
using input_edge_index = strong_value<struct input_edge_index_tag, int>;

struct input_refusal
{
    refusal_kind kind{};
    std::optional<loop_index> loop;
    std::optional<std::variant<input_vertex_index, input_edge_index>> index; // an edge for a weight
    std::string detail;                                                      // for people; not a contract
};
}
