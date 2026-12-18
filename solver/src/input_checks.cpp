#include "fp_guard.h"

#include "input_checks.h"

#include "number_semantics.h"
#include "refusal.h"
#include "ring.h"
#include "skeleton_solver/hole.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/solve_options.h"
#include "skeleton_solver/vector2.h"
#include "weight_door.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] std::optional<input_refusal> find_vertex_refusal(caller_loop given);

// Each count is compared with the room left, so that no sum can wrap.
bool is_within_input_bounds(std::span<vector2 const> outline, std::span<hole const> holes)
{
    bool const has_too_many_loops = holes.size() >= max_input_vertices;
    bool const is_outline_too_large = outline.size() > max_input_vertices;
    if (has_too_many_loops || is_outline_too_large)
    {
        return false;
    }
    std::size_t room = max_input_vertices - outline.size();
    for (auto const& given : holes)
    {
        if (given.vertices.size() > room)
        {
            return false;
        }
        room -= given.vertices.size();
    }
    return true;
}

std::vector<caller_loop> list_caller_loops(std::span<vector2 const> outline, solve_options options)
{
    std::vector<caller_loop> loops;
    loops.reserve(options.holes.size() + 1);
    loops.push_back(caller_loop{.vertices = outline, .weights = options.weights, .loop = loop_index{0}});
    for (auto const& given : options.holes)
    {
        loop_index const own{static_cast<int>(loops.size())};
        loops.push_back(caller_loop{.vertices = given.vertices, .weights = given.weights, .loop = own});
    }
    return loops;
}

std::optional<input_refusal> find_unsolvable_loop_refusal(std::span<caller_loop const> caller_loops)
{
    for (auto const& given : caller_loops)
    {
        std::optional<input_refusal> refusal = find_vertex_refusal(given);
        if (refusal)
        {
            return refusal;
        }
    }
    return std::nullopt;
}

std::optional<input_refusal> find_vertex_refusal(caller_loop given)
{
    if (given.vertices.size() < minimum_ring_size)
    {
        return make_refusal(refusal_kind::too_few_vertices, {.loop = given.loop, .index = std::nullopt});
    }
    std::span<vector2 const>::iterator const found = std::ranges::find_if(
        given.vertices, [](vector2 vertex) { return !is_finite(vertex.x) || !is_finite(vertex.y); });
    if (found == given.vertices.end())
    {
        return std::nullopt;
    }
    input_vertex_index const vertex{static_cast<int>(found - given.vertices.begin())};
    return make_refusal(refusal_kind::non_finite_vertex, {.loop = given.loop, .index = vertex});
}
}

#include "fp_guard_end.h"
