#include "loop_site.h"

#include <skeleton_solver/input_refusal.h>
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

// Reversing the vertices moves each edge to a new place, so each weight follows its edge.
void reorder_weights_for_reversed_vertices(std::vector<double>& weights);

template <typename Element>
void insert_at(std::vector<Element>& elements, std::size_t at, Element element)
{
    elements.insert(std::next(elements.begin(), static_cast<std::ptrdiff_t>(at)), element);
}

template <typename Element>
void erase_at(std::vector<Element>& elements, std::size_t at)
{
    elements.erase(std::next(elements.begin(), static_cast<std::ptrdiff_t>(at)));
}
}

std::optional<solve_input> apply_edit(solve_input const& input, edit change)
{
    return std::visit([&input](auto const& alternative) { return detail::apply_change(input, alternative); }, change);
}

namespace detail
{
void reorder_weights_for_reversed_vertices(std::vector<double>& weights)
{
    std::ranges::reverse(weights);
    std::ranges::rotate(weights, std::next(weights.begin()));
}

std::optional<solve_input> apply_change(solve_input const& input, move_vertex change)
{
    std::optional<loop_site> const site = find_site(input, change.vertex.loop, change.vertex.vertex.value);
    if (!site)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    changed.loops[site->loop.value].vertices[site->element.value] = change.position;
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, insert_vertex change)
{
    std::optional<loop_site> const site = find_site(input, change.edge.loop, change.edge.edge.value);
    if (!site)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    input_loop& loop = changed.loops[site->loop.value];
    element_slot const inserted = get_insertion_slot(*site);
    if (is_weighted(loop))
    {
        insert_at(loop.weights, inserted.value, loop.weights[site->element.value]);
    }
    insert_at(loop.vertices, inserted.value, change.position);
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, delete_vertex change)
{
    std::optional<loop_site> const site = find_site(input, change.vertex.loop, change.vertex.vertex.value);
    bool const is_last_vertex = site && input.loops[site->loop.value].vertices.size() == 1;
    if (!site || is_last_vertex)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    input_loop& loop = changed.loops[site->loop.value];
    if (is_weighted(loop))
    {
        erase_at(loop.weights, site->element.value);
    }
    erase_at(loop.vertices, site->element.value);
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
    erase_at(changed.loops, *loop_at);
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
        reorder_weights_for_reversed_vertices(loop.weights);
    }
    return changed;
}

std::optional<solve_input> apply_change(solve_input const& input, set_weight change)
{
    std::optional<loop_site> const site = find_site(input, change.edge.loop, change.edge.edge.value);
    if (!site)
    {
        return std::nullopt;
    }
    input_loop const& held = input.loops[site->loop.value];
    bool const can_take = held.weights.empty() || is_weighted(held);
    if (!can_take)
    {
        return std::nullopt;
    }
    solve_input changed = input;
    input_loop& loop = changed.loops[site->loop.value];
    if (loop.weights.empty())
    {
        loop.weights.assign(loop.vertices.size(), 1.0);
    }
    loop.weights[site->element.value] = change.weight.value;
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
