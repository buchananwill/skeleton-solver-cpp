#pragma once

#include "skeleton_solver/input_refusal.h"

#include <optional>
#include <variant>

namespace skeleton_solver::detail
{
// input-refusal.ts InputRefusalPlace.
struct refusal_place
{
    std::optional<loop_index> loop;
    std::optional<std::variant<input_vertex_index, input_edge_index>> index;
};

[[nodiscard]] input_refusal make_refusal(refusal_kind kind, refusal_place place = {});
}
