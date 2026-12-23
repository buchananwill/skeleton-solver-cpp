#include "inspection_lines.h"
#include "kept_selection.h"
#include "loop_site.h"
#include "point_text.h"
#include "shown_result.h"
#include "solved_elements.h"
#include "vector_element.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/solve_result.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/inspection.h>
#include <skeleton_solver_demo/live_solve.h>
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
[[nodiscard]] std::string make_node_text(std::optional<skeleton_solver::node_id> const& mapped);
[[nodiscard]] std::string make_weight_text(input_loop const& held, element_slot edge);
void append_vertex_node_line(session const& shown, loop_vertex selected, inspection_lines& lines);
void append_solved_edge_lines(session const& shown, loop_edge selected, inspection_lines& lines);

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
    auto const result = find_current_result(shown);
    auto const map = result ? find_element(result->get().loop_maps, *at) : std::nullopt;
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
    std::optional<loop_site> const site = find_site(input, selected.loop, selected.vertex.value);
    if (!site)
    {
        return {name + " not in the input"};
    }
    inspection_lines lines{name,
                           "position " + make_point_text(input.loops[site->loop.value].vertices[site->element.value])};
    append_vertex_node_line(shown, selected, lines);
    return lines;
}

inspection_lines inspect(session const& shown, loop_edge selected)
{
    solve_input const& input = get_input(shown);
    std::string const name =
        "edge " + std::to_string(selected.edge.value) + " of loop " + std::to_string(selected.loop.value);
    std::optional<loop_site> const site = find_site(input, selected.loop, selected.edge.value);
    if (!site)
    {
        return {name + " not in the input"};
    }
    inspection_lines lines{name, make_weight_text(input.loops[site->loop.value], site->element)};
    append_solved_edge_lines(shown, selected, lines);
    return lines;
}

void append_vertex_node_line(session const& shown, loop_vertex selected, inspection_lines& lines)
{
    auto const result = find_current_result(shown);
    if (!result)
    {
        return;
    }
    std::optional<solved_vertex> const solved = find_solved_vertex(result->get(), selected);
    lines.push_back(solved ? make_node_text(solved->node) : "node not in the result");
}

std::string make_node_text(std::optional<skeleton_solver::node_id> const& mapped)
{
    return mapped ? "node " + std::to_string(mapped->value) : "removed";
}

std::string make_weight_text(input_loop const& held, element_slot edge)
{
    if (is_weighted(held))
    {
        return "weight " + format_number(held.weights[edge.value]);
    }
    if (held.weights.empty())
    {
        return "weight not given";
    }
    return "weight not usable, " + std::to_string(held.weights.size()) + " weights for "
           + std::to_string(held.vertices.size()) + " vertices";
}

void append_solved_edge_lines(session const& shown, loop_edge selected, inspection_lines& lines)
{
    auto const result = find_current_result(shown);
    if (!result)
    {
        return;
    }
    std::optional<skeleton_solver::edge_id> const solved = find_solved_edge(result->get(), selected);
    if (!solved)
    {
        lines.emplace_back("solved edge not in the result");
        return;
    }
    lines.push_back("solved edge " + std::to_string(solved->value));
    std::optional<double> const weight = find_exterior_weight(result->get().graph, *solved);
    if (weight)
    {
        lines.push_back("exterior weight " + format_number(*weight));
    }
}
}

std::vector<std::string> compose_inspection(session const& shown)
{
    selection const inspected = is_solving(shown) ? detail::drop_graph_selection(shown.selected) : shown.selected;
    return std::visit([&shown](auto selected) { return detail::inspect(shown, selected); }, inspected);
}
}
