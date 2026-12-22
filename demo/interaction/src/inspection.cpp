#include "inspection_lines.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/solve_result.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/inspection.h>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] std::optional<input_place> find_input_place(solve_input const& input, skeleton_solver::loop_index loop,
                                                          int element);
// Whether the loop gives each of its edges a weight; an unweighted loop and one of the wrong length do not.
[[nodiscard]] bool is_weighted_loop(input_loop const& held);
[[nodiscard]] std::string make_vertex_node_text(skeleton_solver::loop_map const& map, element_place vertex);
[[nodiscard]] std::string make_weight_text(input_loop const& held, element_place edge);
void append_vertex_node_line(session const& shown, input_place site, inspection_lines& lines);
void append_solved_edge_lines(session const& shown, input_place site, inspection_lines& lines);

inspection_lines inspect(session const& shown, skeleton_solver::loop_index selected)
{
    solve_input const& input = get_input(shown);
    std::optional<std::size_t> const at = find_index(selected.value, input.loops.size());
    if (!at)
    {
        return {"loop " + std::to_string(selected.value) + " not in the input"};
    }
    input_loop const& held = input.loops[*at];
    inspection_lines lines{"loop " + std::to_string(selected.value), "vertices " + std::to_string(held.vertices.size()),
                           "weights " + std::to_string(held.weights.size())};
    auto const map = find_shown_loop_map(shown, loop_place{*at});
    if (map)
    {
        lines.emplace_back(map->get().reversed ? "reversed yes" : "reversed no");
    }
    return lines;
}

inspection_lines inspect(session const& shown, loop_vertex selected)
{
    solve_input const& input = get_input(shown);
    std::string const name =
        "vertex " + std::to_string(selected.vertex.value) + " of loop " + std::to_string(selected.loop.value);
    std::optional<input_place> const site = find_input_place(input, selected.loop, selected.vertex.value);
    if (!site)
    {
        return {name + " not in the input"};
    }
    inspection_lines lines{name,
                           "position " + make_point_text(input.loops[site->loop.value].vertices[site->element.value])};
    append_vertex_node_line(shown, *site, lines);
    return lines;
}

inspection_lines inspect(session const& shown, loop_edge selected)
{
    solve_input const& input = get_input(shown);
    std::string const name =
        "edge " + std::to_string(selected.edge.value) + " of loop " + std::to_string(selected.loop.value);
    std::optional<input_place> const site = find_input_place(input, selected.loop, selected.edge.value);
    if (!site)
    {
        return {name + " not in the input"};
    }
    inspection_lines lines{name, make_weight_text(input.loops[site->loop.value], site->element)};
    append_solved_edge_lines(shown, *site, lines);
    return lines;
}

std::optional<input_place> find_input_place(solve_input const& input, skeleton_solver::loop_index loop, int element)
{
    std::optional<std::size_t> const loop_at = find_index(loop.value, input.loops.size());
    if (!loop_at)
    {
        return std::nullopt;
    }
    std::optional<std::size_t> const element_at = find_index(element, input.loops[*loop_at].vertices.size());
    if (!element_at)
    {
        return std::nullopt;
    }
    return input_place{.loop = loop_place{*loop_at}, .element = element_place{*element_at}};
}

bool is_weighted_loop(input_loop const& held)
{
    return !held.weights.empty() && held.weights.size() == held.vertices.size();
}

void append_vertex_node_line(session const& shown, input_place site, inspection_lines& lines)
{
    if (!find_shown_result(shown))
    {
        return;
    }
    auto const map = find_shown_loop_map(shown, site.loop);
    lines.push_back(map ? make_vertex_node_text(map->get(), site.element) : "node not in the result");
}

std::string make_vertex_node_text(skeleton_solver::loop_map const& map, element_place vertex)
{
    if (vertex.value >= map.vertex_to_node.size())
    {
        return "node not in the result";
    }
    std::optional<skeleton_solver::node_id> const& mapped = map.vertex_to_node[vertex.value];
    return mapped ? "node " + std::to_string(mapped->value) : "removed";
}

std::string make_weight_text(input_loop const& held, element_place edge)
{
    return is_weighted_loop(held) ? "weight " + format_number(held.weights[edge.value]) : "weight not given";
}

void append_solved_edge_lines(session const& shown, input_place site, inspection_lines& lines)
{
    auto const result = find_shown_result(shown);
    if (!result)
    {
        return;
    }
    auto const map = find_shown_loop_map(shown, site.loop);
    if (!map || site.element.value >= map->get().edge_to_edge.size())
    {
        lines.emplace_back("solved edge not in the result");
        return;
    }
    skeleton_solver::edge_id const solved = map->get().edge_to_edge[site.element.value];
    lines.push_back("solved edge " + std::to_string(solved.value));
    std::vector<double> const& weights = result->get().graph.exterior_weights;
    std::optional<std::size_t> const weight_at = find_index(solved.value, weights.size());
    if (weight_at)
    {
        lines.push_back("exterior weight " + format_number(weights[*weight_at]));
    }
}
}

std::vector<std::string> compose_inspection(session const& shown)
{
    return std::visit([&shown](auto selected) { return detail::inspect(shown, selected); }, shown.selected);
}
}
