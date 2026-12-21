#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/solve_input.h>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, move_vertex change);
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, insert_vertex change);
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, delete_vertex change);
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, add_hole change);
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, delete_hole change);
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, reverse_loop change);
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, set_weight change);
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, clear_weights change);
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, set_perceptual_floor change);
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, set_noise_floor change);
[[nodiscard]] std::optional<solve_input> apply_change(solve_input const& input, set_winding change);

// Whether the loop gives each of its edges a weight; an unweighted loop and one of the wrong length do not.
[[nodiscard]] bool is_weighted(input_loop const& loop);
}

std::optional<solve_input> apply_edit(solve_input const& input, edit change)
{
    return std::visit([&input](auto const& alternative) { return detail::apply_change(input, alternative); }, change);
}

namespace detail
{
bool is_weighted(input_loop const& loop)
{
    return !loop.weights.empty() && loop.weights.size() == loop.vertices.size();
}

std::optional<solve_input> apply_change(solve_input const& input, move_vertex change)
{
    std::optional<std::size_t> const loop_at = find_index(change.vertex.loop.value, input.loops.size());
    if (!loop_at)
    {
        return std::nullopt;
    }
    std::optional<std::size_t> const vertex_at =
        find_index(change.vertex.vertex.value, input.loops[*loop_at].vertices.size());
    if (!vertex_at)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    changed.loops[*loop_at].vertices[*vertex_at] = change.position;
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, insert_vertex change)
{
    std::optional<std::size_t> const loop_at = find_index(change.edge.loop.value, input.loops.size());
    if (!loop_at)
    {
        return std::nullopt;
    }
    std::optional<std::size_t> const edge_at =
        find_index(change.edge.edge.value, input.loops[*loop_at].vertices.size());
    if (!edge_at)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    input_loop& loop = changed.loops[*loop_at];
    auto const after = static_cast<std::ptrdiff_t>(*edge_at + 1);
    if (is_weighted(loop))
    {
        double const kept = loop.weights[*edge_at];
        loop.weights.insert(std::next(loop.weights.begin(), after), kept);
    }
    loop.vertices.insert(std::next(loop.vertices.begin(), after), change.position);
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, delete_vertex change)
{
    std::optional<std::size_t> const loop_at = find_index(change.vertex.loop.value, input.loops.size());
    if (!loop_at)
    {
        return std::nullopt;
    }
    std::optional<std::size_t> const vertex_at =
        find_index(change.vertex.vertex.value, input.loops[*loop_at].vertices.size());
    bool const is_last_vertex = input.loops[*loop_at].vertices.size() == 1;
    if (!vertex_at || is_last_vertex)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    input_loop& loop = changed.loops[*loop_at];
    auto const at = static_cast<std::ptrdiff_t>(*vertex_at);
    if (is_weighted(loop))
    {
        loop.weights.erase(std::next(loop.weights.begin(), at));
    }
    loop.vertices.erase(std::next(loop.vertices.begin(), at));
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, add_hole change)
{
    double const side = change.half_side.value;
    skeleton_solver::vector2 const centre = change.centre;
    solve_input changed = input;
    changed.loops.push_back(input_loop{.vertices = {{.x = centre.x - side, .y = centre.y - side},
                                                    {.x = centre.x + side, .y = centre.y - side},
                                                    {.x = centre.x + side, .y = centre.y + side},
                                                    {.x = centre.x - side, .y = centre.y + side}},
                                       .weights = {}});
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, delete_hole change)
{
    std::optional<std::size_t> const loop_at = find_index(change.loop.value, input.loops.size());
    bool const is_hole = loop_at && *loop_at != 0;
    if (!is_hole)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    changed.loops.erase(std::next(changed.loops.begin(), static_cast<std::ptrdiff_t>(*loop_at)));
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, reverse_loop change)
{
    std::optional<std::size_t> const loop_at = find_index(change.loop.value, input.loops.size());
    if (!loop_at)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    input_loop& loop = changed.loops[*loop_at];
    bool const had_weights = is_weighted(loop);
    std::ranges::reverse(loop.vertices);
    if (had_weights)
    {
        std::ranges::reverse(loop.weights);
        std::ranges::rotate(loop.weights, std::next(loop.weights.begin()));
    }
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, set_weight change)
{
    std::optional<std::size_t> const loop_at = find_index(change.edge.loop.value, input.loops.size());
    if (!loop_at)
    {
        return std::nullopt;
    }
    input_loop const& held = input.loops[*loop_at];
    std::optional<std::size_t> const edge_at = find_index(change.edge.edge.value, held.vertices.size());
    bool const can_take = held.weights.empty() || is_weighted(held);
    if (!edge_at || !can_take)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    input_loop& loop = changed.loops[*loop_at];
    if (loop.weights.empty())
    {
        loop.weights.assign(loop.vertices.size(), 1.0);
    }
    loop.weights[*edge_at] = change.weight.value;
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, clear_weights change)
{
    std::optional<std::size_t> const loop_at = find_index(change.loop.value, input.loops.size());
    if (!loop_at)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    changed.loops[*loop_at].weights.clear();
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, set_perceptual_floor change)
{
    solve_input changed = input;
    changed.perceptual_floor = change.value;
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, set_noise_floor change)
{
    solve_input changed = input;
    changed.noise_floor = change.value;
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, set_winding change)
{
    solve_input changed = input;
    changed.winding = change.value;
    return changed;
}
}
}
