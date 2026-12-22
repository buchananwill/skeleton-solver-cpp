#include "kept_selection.h"

#include "loop_site.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>

#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/solve_input.h>
#include <utility>
#include <variant>

namespace skeleton_solver_demo::detail
{
enum class index_move { remove, open };

// An index is removed, so the ones above it come down and it names nothing, or a gap is opened, so the ones from it up
// go up.
struct index_rule
{
    index_move move;
    int at;
};

template <typename Change>
concept keeps_indices =
    std::same_as<Change, move_vertex> || std::same_as<Change, add_hole> || std::same_as<Change, set_weight>
    || std::same_as<Change, clear_weights> || std::same_as<Change, set_perceptual_floor>
    || std::same_as<Change, set_noise_floor> || std::same_as<Change, set_winding>;

[[nodiscard]] std::optional<int> move_index(int index, index_rule rule);
[[nodiscard]] bool is_within(int index, int size);
[[nodiscard]] int get_index(loop_vertex element);
[[nodiscard]] int get_index(loop_edge element);
[[nodiscard]] selection with_index(loop_vertex element, int index);
[[nodiscard]] selection with_index(loop_edge element, int index);
[[nodiscard]] selection move_loop(selection chosen, skeleton_solver::loop_index loop, index_rule rule);
[[nodiscard]] selection reindex_elements(selection chosen, skeleton_solver::loop_index loop, index_rule rule);
[[nodiscard]] selection reindex_loops(selection chosen, index_rule rule);
[[nodiscard]] selection reverse_elements(selection chosen, skeleton_solver::loop_index loop, solve_input const& input);
[[nodiscard]] selection get_inserted_vertex(insert_vertex change, solve_input const& edited);
[[nodiscard]] bool is_stray_selection(solve_input const& input, selection const& chosen);

[[nodiscard]] selection follow_change(selection, insert_vertex change, solve_input const& edited);
[[nodiscard]] selection follow_change(selection previous, delete_vertex change, solve_input const&);
[[nodiscard]] selection follow_change(selection previous, delete_hole change, solve_input const&);
[[nodiscard]] selection follow_change(selection previous, reverse_loop change, solve_input const& edited);
template <keeps_indices Change>
[[nodiscard]] selection follow_change(selection previous, Change, solve_input const&)
{
    return previous;
}

[[nodiscard]] selection follow_change_back(selection previous, insert_vertex change, solve_input const& original);
[[nodiscard]] selection follow_change_back(selection previous, delete_vertex change, solve_input const&);
[[nodiscard]] selection follow_change_back(selection previous, delete_hole change, solve_input const&);
[[nodiscard]] selection follow_change_back(selection previous, reverse_loop change, solve_input const& original);
template <keeps_indices Change>
[[nodiscard]] selection follow_change_back(selection previous, Change, solve_input const&)
{
    return previous;
}

selection follow_edit(selection previous, edit change, solve_input const& edited)
{
    selection const followed = std::visit(
        [&previous, &edited](auto alternative) { return follow_change(previous, alternative, edited); }, change);
    return is_stray_selection(edited, followed) ? selection{} : followed;
}

selection follow_edit_back(selection previous, edit change, solve_input const& original)
{
    selection const followed = std::visit(
        [&previous, &original](auto alternative) { return follow_change_back(previous, alternative, original); },
        change);
    return is_stray_selection(original, followed) ? selection{} : followed;
}

selection drop_graph_selection(selection previous)
{
    bool const is_graph_element = std::holds_alternative<skeleton_solver::node_id>(previous)
                                  || std::holds_alternative<skeleton_solver::edge_id>(previous);
    return is_graph_element ? selection{} : previous;
}

std::optional<int> move_index(int index, index_rule rule)
{
    if (rule.move == index_move::open)
    {
        if (index < rule.at)
        {
            return index;
        }
        return index < (std::numeric_limits<int>::max)() ? std::optional<int>{index + 1} : std::nullopt;
    }
    if (index == rule.at)
    {
        return std::nullopt;
    }
    return index > rule.at ? index - 1 : index;
}

bool is_within(int index, int size)
{
    return index >= 0 && index < size;
}

int get_index(loop_vertex element)
{
    return element.vertex.value;
}

int get_index(loop_edge element)
{
    return element.edge.value;
}

selection with_index(loop_vertex element, int index)
{
    return loop_vertex{.loop = element.loop, .vertex = skeleton_solver::input_vertex_index{index}};
}

selection with_index(loop_edge element, int index)
{
    return loop_edge{.loop = element.loop, .edge = skeleton_solver::input_edge_index{index}};
}

selection move_loop(selection chosen, skeleton_solver::loop_index loop, index_rule rule)
{
    std::optional<int> const moved = move_index(loop.value, rule);
    if (!moved)
    {
        return selection{};
    }
    skeleton_solver::loop_index const moved_loop{*moved};
    if (std::holds_alternative<loop_vertex>(chosen))
    {
        return loop_vertex{.loop = moved_loop, .vertex = std::get<loop_vertex>(chosen).vertex};
    }
    if (std::holds_alternative<loop_edge>(chosen))
    {
        return loop_edge{.loop = moved_loop, .edge = std::get<loop_edge>(chosen).edge};
    }
    return moved_loop;
}

selection reindex_elements(selection chosen, skeleton_solver::loop_index loop, index_rule rule)
{
    if (std::holds_alternative<loop_vertex>(chosen) && std::get<loop_vertex>(chosen).loop == loop)
    {
        loop_vertex const vertex = std::get<loop_vertex>(chosen);
        std::optional<int> const moved = move_index(get_index(vertex), rule);
        return moved ? with_index(vertex, *moved) : selection{};
    }
    if (std::holds_alternative<loop_edge>(chosen) && std::get<loop_edge>(chosen).loop == loop)
    {
        loop_edge const edge = std::get<loop_edge>(chosen);
        std::optional<int> const moved = move_index(get_index(edge), rule);
        return moved ? with_index(edge, *moved) : selection{};
    }
    return chosen;
}

selection reindex_loops(selection chosen, index_rule rule)
{
    if (std::holds_alternative<skeleton_solver::loop_index>(chosen))
    {
        return move_loop(chosen, std::get<skeleton_solver::loop_index>(chosen), rule);
    }
    if (std::holds_alternative<loop_vertex>(chosen))
    {
        return move_loop(chosen, std::get<loop_vertex>(chosen).loop, rule);
    }
    if (std::holds_alternative<loop_edge>(chosen))
    {
        return move_loop(chosen, std::get<loop_edge>(chosen).loop, rule);
    }
    return chosen;
}

// Vertex j of a loop of m vertices becomes m - 1 - j, and edge j becomes (m - 2 - j) mod m (demo 22).
selection reverse_elements(selection chosen, skeleton_solver::loop_index loop, solve_input const& input)
{
    std::optional<std::size_t> const loop_at = find_index(loop.value, input.loops.size());
    if (!loop_at || !std::in_range<int>(input.loops[*loop_at].vertices.size()))
    {
        return chosen;
    }
    auto const size = static_cast<int>(input.loops[*loop_at].vertices.size());
    if (std::holds_alternative<loop_vertex>(chosen) && std::get<loop_vertex>(chosen).loop == loop)
    {
        loop_vertex const vertex = std::get<loop_vertex>(chosen);
        return is_within(get_index(vertex), size) ? with_index(vertex, size - 1 - get_index(vertex)) : selection{};
    }
    if (std::holds_alternative<loop_edge>(chosen) && std::get<loop_edge>(chosen).loop == loop)
    {
        loop_edge const edge = std::get<loop_edge>(chosen);
        return is_within(get_index(edge), size) ? with_index(edge, (size - 2 - get_index(edge) + size) % size)
                                                : selection{};
    }
    return chosen;
}

selection get_inserted_vertex(insert_vertex change, solve_input const& edited)
{
    std::optional<loop_site> const site = find_site(edited, change.edge.loop, change.edge.edge.value);
    if (!site || !std::in_range<int>(get_insertion_slot(*site).value))
    {
        return selection{};
    }
    return loop_vertex{.loop = change.edge.loop,
                       .vertex =
                           skeleton_solver::input_vertex_index{static_cast<int>(get_insertion_slot(*site).value)}};
}

bool is_stray_selection(solve_input const& input, selection const& chosen)
{
    if (std::holds_alternative<skeleton_solver::loop_index>(chosen))
    {
        return !find_index(std::get<skeleton_solver::loop_index>(chosen).value, input.loops.size()).has_value();
    }
    if (std::holds_alternative<loop_vertex>(chosen))
    {
        loop_vertex const vertex = std::get<loop_vertex>(chosen);
        return !find_site(input, vertex.loop, get_index(vertex)).has_value();
    }
    if (std::holds_alternative<loop_edge>(chosen))
    {
        loop_edge const edge = std::get<loop_edge>(chosen);
        return !find_site(input, edge.loop, get_index(edge)).has_value();
    }
    return false;
}

selection follow_change(selection, insert_vertex change, solve_input const& edited)
{
    return get_inserted_vertex(change, edited);
}

selection follow_change(selection previous, delete_vertex change, solve_input const&)
{
    return reindex_elements(previous, change.vertex.loop, {.move = index_move::remove, .at = get_index(change.vertex)});
}

selection follow_change(selection previous, delete_hole change, solve_input const&)
{
    return reindex_loops(previous, {.move = index_move::remove, .at = change.loop.value});
}

selection follow_change(selection previous, reverse_loop change, solve_input const& edited)
{
    return reverse_elements(previous, change.loop, edited);
}

selection follow_change_back(selection previous, insert_vertex change, solve_input const& original)
{
    std::optional<loop_site> const site = find_site(original, change.edge.loop, change.edge.edge.value);
    if (!site || !std::in_range<int>(get_insertion_slot(*site).value))
    {
        return selection{};
    }
    return reindex_elements(previous, change.edge.loop,
                            {.move = index_move::remove, .at = static_cast<int>(get_insertion_slot(*site).value)});
}

selection follow_change_back(selection previous, delete_vertex change, solve_input const&)
{
    return reindex_elements(previous, change.vertex.loop, {.move = index_move::open, .at = get_index(change.vertex)});
}

selection follow_change_back(selection previous, delete_hole change, solve_input const&)
{
    return reindex_loops(previous, {.move = index_move::open, .at = change.loop.value});
}

selection follow_change_back(selection previous, reverse_loop change, solve_input const& original)
{
    return reverse_elements(previous, change.loop, original);
}
}
